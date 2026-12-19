#include "lm_overlay.h"
#include "net_client.h"
#include <android/native_window_jni.h>
#include <android/log.h>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <jni.h>
#include <memory>
#include <mutex>
#include <string>
#include <unistd.h>
#include <vector>

using namespace lm;

namespace {

JavaVM* gVm = nullptr;
std::unique_ptr<Overlay> gOverlay;
std::mutex gMutex;
std::atomic<int> gDiagFd{-1};
std::string gFontPath;
std::string gPresetPath;

struct JavaSink final : ConfigSink {
    jobject bridge = nullptr;
    jclass cls = nullptr;
    jmethodID mToggle = nullptr;
    jmethodID mSlider = nullptr;
    jmethodID mRadio = nullptr;
    bool valid = false;

    void release(JNIEnv* env) {
        if (env) {
            if (bridge) env->DeleteGlobalRef(bridge);
            if (cls) env->DeleteGlobalRef(cls);
        }
        bridge = nullptr;
        cls = nullptr;
        mToggle = mSlider = mRadio = nullptr;
        valid = false;
    }

    void bind(JNIEnv* env, jobject obj) {
        release(env);
        if (!env || !obj) return;
        bridge = env->NewGlobalRef(obj);
        if (!bridge) return;
        cls = static_cast<jclass>(env->NewGlobalRef(env->GetObjectClass(obj)));
        if (!cls) {
            release(env);
            return;
        }
        mToggle = env->GetMethodID(cls, "onToggle", "(Ljava/lang/String;Z)V");
        mSlider = env->GetMethodID(cls, "onSlider", "(Ljava/lang/String;I)V");
        mRadio = env->GetMethodID(cls, "onRadio", "(Ljava/lang/String;I)V");
        if (env->ExceptionCheck()) env->ExceptionClear();
        valid = mToggle && mSlider && mRadio;
    }

    JNIEnv* env() {
        if (!gVm) return nullptr;
        JNIEnv* e = nullptr;
        const jint st = gVm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6);
        if (st == JNI_EDETACHED || !e) {
            JavaVMAttachArgs args{JNI_VERSION_1_6, const_cast<char*>("LMGUI-Render"), nullptr};
            if (gVm->AttachCurrentThread(&e, &args) != JNI_OK) return nullptr;
        }
        return e;
    }

    template <typename Call>
    void invoke(Call&& call) {
        if (!valid || !bridge) return;
        JNIEnv* e = env();
        if (!e) return;
        call(e);
        if (e->ExceptionCheck()) e->ExceptionClear();
    }

    void onToggle(const std::string& key, bool enabled) override {
        NetClient::Instance().onConfigChanged(key, enabled ? 1 : 0);
        invoke([&](JNIEnv* e) {
            if (!mToggle) return;
            jstring k = e->NewStringUTF(key.c_str());
            if (!k) return;
            e->CallVoidMethod(bridge, mToggle, k, static_cast<jboolean>(enabled));
            e->DeleteLocalRef(k);
        });
    }

    void onSlider(const std::string& key, int value) override {
        NetClient::Instance().onConfigChanged(key, value);
        invoke([&](JNIEnv* e) {
            if (!mSlider) return;
            jstring k = e->NewStringUTF(key.c_str());
            if (!k) return;
            e->CallVoidMethod(bridge, mSlider, k, static_cast<jint>(value));
            e->DeleteLocalRef(k);
        });
    }

    void onRadio(const std::string& key, int index) override {
        NetClient::Instance().onConfigChanged(key, index);
        invoke([&](JNIEnv* e) {
            if (!mRadio) return;
            jstring k = e->NewStringUTF(key.c_str());
            if (!k) return;
            e->CallVoidMethod(bridge, mRadio, k, static_cast<jint>(index));
            e->DeleteLocalRef(k);
        });
    }

    bool getToggle(const std::string&) const override { return false; }
    int getSlider(const std::string&, int def) const override { return def; }
    int getRadio(const std::string&, int def) const override { return def; }
};

std::unique_ptr<JavaSink> gJavaSink;

void signalHandler(int sig, siginfo_t* info, void*) {
    const char* name = "SIGNAL";
    switch (sig) {
        case SIGSEGV: name = "SIGSEGV"; break;
        case SIGABRT: name = "SIGABRT"; break;
        case SIGBUS: name = "SIGBUS"; break;
        case SIGILL: name = "SIGILL"; break;
        case SIGFPE: name = "SIGFPE"; break;
        default: break;
    }
    const int fd = gDiagFd.load();
    if (fd >= 0) {
        char buf[128];
        int n = 0;
        const char* p = name;
        while (*p && n < 100) buf[n++] = *p++;
        p = " addr=";
        while (*p && n < 110) buf[n++] = *p++;
        unsigned long addr = info ? reinterpret_cast<unsigned long>(info->si_addr) : 0;
        char hex[17];
        int h = 0;
        if (addr == 0) hex[h++] = '0';
        while (addr > 0 && h < 16) {
            const int d = static_cast<int>(addr & 0xf);
            hex[h++] = static_cast<char>(d < 10 ? '0' + d : 'a' + d - 10);
            addr >>= 4;
        }
        while (h > 0 && n < 120) buf[n++] = hex[--h];
        buf[n++] = '\n';
        const ssize_t ignored = write(fd, buf, static_cast<size_t>(n));
        (void)ignored;
    }
    _exit(128 + sig);
}

} // namespace

namespace lm {

void diagWrite(const char* msg) {
    const int fd = gDiagFd.load();
    if (fd >= 0 && msg) {
        const ssize_t ignored = write(fd, msg, std::strlen(msg));
        (void)ignored;
    }
}

} // namespace lm

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    gVm = vm;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_lm_gui_LmNative_nativeSetPaths(JNIEnv* env, jclass, jstring fontPath, jstring presetPath) {
    auto fromJava = [env](jstring js) -> std::string {
        if (!js) return std::string();
        const char* c = env->GetStringUTFChars(js, nullptr);
        if (!c) return std::string();
        std::string out(c);
        env->ReleaseStringUTFChars(js, c);
        return out;
    };
    const std::string font = fromJava(fontPath);
    const std::string preset = fromJava(presetPath);
    std::lock_guard<std::mutex> lock(gMutex);
    gFontPath = font;
    gPresetPath = preset;
    if (gOverlay) gOverlay->setPaths(gFontPath, gPresetPath);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_lm_gui_LmNative_nativeStart(JNIEnv* env, jclass, jobject surface, jfloat density) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!surface) return JNI_FALSE;
    if (gOverlay && gOverlay->running()) return JNI_TRUE;
    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (!window) return JNI_FALSE;
    gOverlay = std::make_unique<Overlay>();
    gOverlay->setPaths(gFontPath, gPresetPath);
    if (gJavaSink) gOverlay->setSink(gJavaSink.get());
    const bool ok = gOverlay->start(window, density > 0.0f ? density : 1.0f);
    if (!ok) {
        ANativeWindow_release(window);
        gOverlay.reset();
    } else {
        NetClient::Instance().start();
    }
    return ok ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_lm_gui_LmNative_nativeStop(JNIEnv*, jclass) {
    std::unique_ptr<Overlay> old;
    {
        std::lock_guard<std::mutex> lock(gMutex);
        old = std::move(gOverlay);
    }
    if (old) old->stop();
    old.reset();
    NetClient::Instance().stop();
}

extern "C" JNIEXPORT void JNICALL
Java_com_lm_gui_LmNative_nativeTouch(JNIEnv*, jclass, jfloat x, jfloat y, jint action) {
    Overlay* o = nullptr;
    {
        std::lock_guard<std::mutex> lock(gMutex);
        o = gOverlay.get();
    }
    if (o) o->pushTouch(TouchEvent{x, y, action});
}

extern "C" JNIEXPORT void JNICALL
Java_com_lm_gui_LmNative_nativeUploadPixels(JNIEnv* env, jclass, jstring name, jint width, jint height, jintArray pixels) {
    if (!name || !pixels || width <= 0 || height <= 0 || width > 8192 || height > 8192) return;
    const jsize count = env->GetArrayLength(pixels);
    if (count < static_cast<jsize>(width) * static_cast<jsize>(height)) return;
    const char* cname = env->GetStringUTFChars(name, nullptr);
    if (!cname) return;
    jint* argb = env->GetIntArrayElements(pixels, nullptr);
    if (!argb) {
        env->ReleaseStringUTFChars(name, cname);
        return;
    }
    const size_t n = static_cast<size_t>(width) * static_cast<size_t>(height);
    std::vector<uint8_t> rgba(n * 4);
    for (size_t i = 0; i < n; ++i) {
        const jint p = argb[i];
        rgba[i * 4 + 0] = static_cast<uint8_t>((p >> 16) & 0xff);
        rgba[i * 4 + 1] = static_cast<uint8_t>((p >> 8) & 0xff);
        rgba[i * 4 + 2] = static_cast<uint8_t>(p & 0xff);
        rgba[i * 4 + 3] = static_cast<uint8_t>((p >> 24) & 0xff);
    }
    Overlay* o = nullptr;
    {
        std::lock_guard<std::mutex> lock(gMutex);
        o = gOverlay.get();
    }
    if (o) o->uploadTexture(cname, width, height, rgba.data(), width * 4);
    env->ReleaseIntArrayElements(pixels, argb, JNI_ABORT);
    env->ReleaseStringUTFChars(name, cname);
}

extern "C" JNIEXPORT void JNICALL
Java_com_lm_gui_LmNative_nativeSetBridge(JNIEnv* env, jclass, jobject bridge) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (!gJavaSink) gJavaSink = std::make_unique<JavaSink>();
    gJavaSink->bind(env, bridge);
    if (gOverlay) gOverlay->setSink(gJavaSink.get());
}

extern "C" JNIEXPORT void JNICALL
Java_com_lm_gui_LmNative_nativeToggleVisible(JNIEnv*, jclass) {
    Overlay* o = nullptr;
    {
        std::lock_guard<std::mutex> lock(gMutex);
        o = gOverlay.get();
    }
    if (o && o->ui()) o->ui()->toggleVisible();
}

extern "C" JNIEXPORT void JNICALL
Java_com_lm_gui_LmNative_nativeSetDiagFd(JNIEnv*, jclass, jint fd) {
    std::lock_guard<std::mutex> lock(gMutex);
    gDiagFd.store(fd);
    if (fd >= 0) {
        struct sigaction sa{};
        sa.sa_sigaction = signalHandler;
        sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
        sigemptyset(&sa.sa_mask);
        for (int sig : {SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE}) {
            sigaction(sig, &sa, nullptr);
        }
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_lm_gui_LmNative_nativeGetTouchRect(JNIEnv* env, jclass, jintArray out) {
    if (!out || env->GetArrayLength(out) < 4) return JNI_FALSE;
    Overlay* o = nullptr;
    {
        std::lock_guard<std::mutex> lock(gMutex);
        o = gOverlay.get();
    }
    float x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    if (!o || !o->ui() || !o->ui()->touchRect(&x1, &y1, &x2, &y2)) return JNI_FALSE;
    jint r[4] = {static_cast<jint>(x1), static_cast<jint>(y1),
                 static_cast<jint>(x2), static_cast<jint>(y2)};
    env->SetIntArrayRegion(out, 0, 4, r);
    return JNI_TRUE;
}
