#include "lm_overlay.h"
#include "net_client.h"
#include "esp_draw.h"
#include "diag.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <algorithm>
#include <chrono>
#include <cstring>

#define LM_LOG(...) __android_log_print(ANDROID_LOG_INFO, "LMGUI", __VA_ARGS__)

namespace lm {

namespace {

constexpr int kMaxPendingEvents = 256;

bool initEgl(EGLDisplay& display, EGLSurface& surface, EGLContext& context, ANativeWindow* window) {
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) return false;
    if (!eglInitialize(display, nullptr, nullptr)) return false;

    const EGLint cfgAttribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 0,
        EGL_STENCIL_SIZE, 0,
        EGL_NONE
    };
    EGLConfig config = nullptr;
    EGLint numConfigs = 0;
    if (!eglChooseConfig(display, cfgAttribs, &config, 1, &numConfigs) || numConfigs < 1) return false;

    const EGLint surfAttribs[] = { EGL_NONE };
    surface = eglCreateWindowSurface(display, config, window, surfAttribs);
    if (surface == EGL_NO_SURFACE) return false;

    const EGLint ctxAttribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttribs);
    if (context == EGL_NO_CONTEXT) return false;

    if (!eglMakeCurrent(display, surface, surface, context)) return false;
    eglSwapInterval(display, 1);
    return true;
}

} // namespace

Overlay::Overlay() = default;
Overlay::~Overlay() { stop(); }

bool Overlay::start(ANativeWindow* window, float density) {
    if (running_.load()) return true;
    if (!window) return false;
    window_ = window;
    density_ = std::max(0.75f, density);
    running_.store(true);
    diagWrite("overlay:start\n");
    thread_ = std::thread(&Overlay::renderLoop, this);
    return true;
}

void Overlay::stop() {
    if (!running_.exchange(false)) return;
    if (thread_.joinable()) thread_.join();
    if (ui_) ui_.reset();
}

void Overlay::pushTouch(const TouchEvent& ev) {
    std::lock_guard<std::mutex> lock(eventMutex_);
    if (static_cast<int>(events_.size()) >= kMaxPendingEvents) {
        events_.erase(events_.begin());
    }
    events_.push_back(ev);
}

void Overlay::uploadTexture(const std::string& name, int width, int height, const void* rgba, int stride) {
    if (!rgba || width <= 0 || height <= 0 || width > 8192 || height > 8192) return;
    PendingTex t;
    t.name = name;
    t.width = width;
    t.height = height;
    t.pixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
    const auto* src = static_cast<const uint8_t*>(rgba);
    for (int y = 0; y < height; ++y) {
        std::memcpy(t.pixels.data() + static_cast<size_t>(y) * width * 4,
                    src + static_cast<size_t>(y) * stride,
                    static_cast<size_t>(width) * 4);
    }
    std::lock_guard<std::mutex> lock(pendingTexMutex_);
    pendingTex_.push_back(std::move(t));
}

void Overlay::handleInput() {
    ImGuiIO& io = ImGui::GetIO();
    std::vector<TouchEvent> evs;
    {
        std::lock_guard<std::mutex> lock(eventMutex_);
        evs.swap(events_);
    }
    for (const auto& ev : evs) {
        io.AddMousePosEvent(ev.x, ev.y);
        if (ev.action == 0) {
            io.AddMouseButtonEvent(0, true);
        } else if (ev.action == 1) {
            io.AddMouseButtonEvent(0, false);
        }
    }
}

void Overlay::renderLoop() {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    ANativeWindow* window = window_;

    diagWrite("render:enter\n");
    if (!window) {
        running_.store(false);
        return;
    }
    if (!initEgl(display, surface, context, window)) {
        wwh_log("render: EGL init FAILED");
        diagWrite("render:egl_fail\n");
        LM_LOG("EGL init failed");
        running_.store(false);
        ANativeWindow_release(window);
        window_ = nullptr;
        return;
    }
    diagWrite("render:egl_ok\n");
    wwh_log("render: EGL ok w=%d h=%d", ANativeWindow_getWidth(window), ANativeWindow_getHeight(window));

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;

    int w = ANativeWindow_getWidth(window);
    int h = ANativeWindow_getHeight(window);
    if (w <= 0 || h <= 0) {
        EGLint ew = 0, eh = 0;
        eglQuerySurface(display, surface, EGL_WIDTH, &ew);
        eglQuerySurface(display, surface, EGL_HEIGHT, &eh);
        w = ew;
        h = eh;
    }
    if (w <= 0) w = 1080;
    if (h <= 0) h = 1920;
    io.DisplaySize = ImVec2(static_cast<float>(w), static_cast<float>(h));
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

    if (!loadFonts(density_)) {
        LM_LOG("Using default font");
    }
    diagWrite("render:fonts_ok\n");

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 18.0f;
    style.FrameRounding = 10.0f;
    style.GrabRounding = 8.0f;
    style.ScrollbarRounding = 8.0f;
    style.WindowPadding = ImVec2(0, 0);
    style.ItemSpacing = ImVec2(8, 8);
    style.TouchExtraPadding = ImVec2(10, 10);

    struct NullSink final : ConfigSink {
        void onToggle(const std::string&, bool) override {}
        void onSlider(const std::string&, int) override {}
        void onRadio(const std::string&, int) override {}
        bool getToggle(const std::string&) const override { return false; }
        int getSlider(const std::string&, int def) const override { return def; }
        int getRadio(const std::string&, int def) const override { return def; }
    };
    static NullSink nullSink;
    ConfigSink& sink = sink_ ? *sink_ : static_cast<ConfigSink&>(nullSink);
    ui_ = std::make_unique<Ui>(buildDefaultModel(), State{}, sink);

    if (!ImGui_ImplOpenGL3_Init("#version 300 es")) {
        wwh_log("render: ImGui GL3 init FAILED");
        diagWrite("render:gl_init_fail\n");
        LM_LOG("ImGui GL3 init failed");
        ImGui::DestroyContext();
        ui_.reset();
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroyContext(display, context);
        eglDestroySurface(display, surface);
        eglTerminate(display);
        running_.store(false);
        ANativeWindow_release(window);
        window_ = nullptr;
        return;
    }
    diagWrite("render:gl_init_ok\n");
    wwh_log("render: GL init ok");

    auto last = std::chrono::steady_clock::now();
    bool firstFrame = true;
    std::vector<wwh::EspEntry> espScratch;
    espScratch.reserve(wwh::kMaxEsp);

    while (running_.load()) {
        const int cw = ANativeWindow_getWidth(window);
        const int ch = ANativeWindow_getHeight(window);
        if (cw > 0 && ch > 0 && (cw != w || ch != h)) {
            w = cw;
            h = ch;
            io.DisplaySize = ImVec2(static_cast<float>(w), static_cast<float>(h));
        }

        handleInput();

        const auto frameStart = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(frameStart - last).count();
        last = frameStart;
        dt = std::min(dt, 0.1f);

        // Upload queued textures on the GL thread
        {
            std::vector<PendingTex> texs;
            {
                std::lock_guard<std::mutex> lock(pendingTexMutex_);
                texs.swap(pendingTex_);
            }
            for (auto& t : texs) {
                GLuint id = 0;
                glGenTextures(1, &id);
                if (id == 0) continue;
                glBindTexture(GL_TEXTURE_2D, id);
                // Mipmaps + trilinear minification keep the 256px icons sharp
                // when they are drawn at 15-20px instead of blurring/aliasing.
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t.width, t.height, 0, GL_RGBA,
                             GL_UNSIGNED_BYTE, t.pixels.data());
                glGenerateMipmap(GL_TEXTURE_2D);
                if (t.name == "logo.png") textures_.logo = id;
                else if (t.name == "header_bg.png") textures_.header = id;
                else if (t.name == "card_bg.png") textures_.card = id;
                else if (t.name == "notice_bg.png") textures_.notice = id;
                else if (t.name.rfind("icon_", 0) == 0) {
                    int idx = -1;
                    if (t.name == "icon_aim.png") idx = IconAim;
                    else if (t.name == "icon_esp.png") idx = IconEsp;
                    else if (t.name == "icon_mem.png") idx = IconMem;
                    else if (t.name == "icon_set.png") idx = IconSet;
                    else if (t.name == "icon_target.png") idx = IconTarget;
                    else if (t.name == "icon_crosshair.png") idx = IconCrosshair;
                    else if (t.name == "icon_eye.png") idx = IconEye;
                    else if (t.name == "icon_hud.png") idx = IconHud;
                    else if (t.name == "icon_lock.png") idx = IconLock;
                    else if (t.name == "icon_info.png") idx = IconInfo;
                    else if (t.name == "icon_radar.png") idx = IconRadar;
                    else if (t.name == "icon_shield.png") idx = IconShield;
                    else if (t.name == "icon_health.png") idx = IconHealth;
                    else if (t.name == "icon_speed.png") idx = IconSpeed;
                    else if (t.name == "icon_box.png") idx = IconBox;
                    else if (t.name == "icon_line.png") idx = IconLine;
                    else if (t.name == "icon_dist.png") idx = IconDist;
                    else if (t.name == "icon_skull.png") idx = IconSkull;
                    if (idx >= 0) textures_.icons[idx] = id;
                }
            }
            if (ui_) ui_->setTextures(textures_);
        }

        if (firstFrame) {
            firstFrame = false;
            diagWrite("render:first_frame\n");
            wwh_log("render: first frame drawn");
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();

        if (ui_) {
            ui_->setRealFps(NetClient::Instance().realFps());
            ui_->setConnected(NetClient::Instance().connected());
            ui_->draw(dt);
        }
        {
            ImDrawList* bg = ImGui::GetBackgroundDrawList();
            NetClient::Instance().snapshotInto(espScratch);
            if (ui_) {
                DrawEsp(bg, static_cast<float>(w), static_cast<float>(h), espScratch,
                        ui_->state(), NetClient::Instance().connected(),
                        NetClient::Instance().realFps(), NetClient::Instance().fovY());
            }
        }

        ImGui::Render();
        glViewport(0, 0, w, h);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        const EGLBoolean swapped = eglSwapBuffers(display, surface);
        if (!swapped) {
            const EGLint err = eglGetError();
            diagWrite("render:swap_fail\n");
            wwh_log("render: swap failed 0x%x", static_cast<unsigned>(err));
            LM_LOG("eglSwapBuffers failed: 0x%x", err);
            if (err == EGL_BAD_SURFACE || err == EGL_CONTEXT_LOST || err == EGL_BAD_CONTEXT) {
                break;
            }
        }

        // eglSwapInterval(1) already syncs to vblank; no extra sleep needed.
        (void)frameStart;
    }

    diagWrite("render:exit\n");
    ImGui_ImplOpenGL3_Shutdown();
    ImGui::DestroyContext();
    ui_.reset();
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);
    if (window) {
        ANativeWindow_release(window);
    }
    window_ = nullptr;
}

} // namespace lm
