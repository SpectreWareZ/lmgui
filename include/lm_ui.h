#pragma once
#include "lm_core.h"
#include <imgui.h>
#include <cstdint>
#include <unordered_map>

namespace lm {

struct Rect {
    ImVec2 Min;
    ImVec2 Max;
    Rect() : Min(0, 0), Max(0, 0) {}
    Rect(const ImVec2& a, const ImVec2& b) : Min(a), Max(b) {}
    float GetWidth() const { return Max.x - Min.x; }
    float GetHeight() const { return Max.y - Min.y; }
    ImVec2 GetCenter() const { return ImVec2((Min.x + Max.x) * 0.5f, (Min.y + Max.y) * 0.5f); }
};

struct Textures {
    unsigned logo = 0;
    unsigned header = 0;
    unsigned card = 0;
    unsigned notice = 0;
    // Asset filename ("icon_eye.png") -> GL texture.
    std::unordered_map<std::string, unsigned> icons;
};

class Ui {
public:
    Ui(PanelModel model, State state, ConfigSink& sink);

    void draw(float dt);
    void setTextures(const Textures& t) { tex_ = t; }
    void setVisible(bool v);
    bool visible() const { return visible_; }
    void toggleVisible() { setVisible(!visible_); }
    void requestScale(float s) { scale_ = s; }
    float scale() const { return scale_; }
    float effectiveScale() const { return effScale(); }
    // Real rendered FPS from the game side; 0 = not available.
    void setRealFps(float fps) { realFps_ = (fps > 0.5f && fps < 1000.0f) ? fps : 0.0f; }
    void setConnected(bool on) { bridgeOn_ = on; }
    void setModuleOnline(bool on) { moduleOn_ = on; }
    void setPresetPath(const std::string& p) { presetPath_ = p; }

    PanelModel& model() { return model_; }
    State& state() { return state_; }

    // Current touchable area in view pixels (panel, or floating logo when hidden).
    bool touchRect(float* x1, float* y1, float* x2, float* y2) const {
        if (!touchValid_) return false;
        *x1 = touchX1_; *y1 = touchY1_; *x2 = touchX2_; *y2 = touchY2_;
        return true;
    }

private:
    void drawHeader(ImDrawList* dl, const ImVec2& pos, float width, float height, float dt);
    void drawTabs(ImDrawList* dl, const ImVec2& pos, float width, float height, float dt);
    void drawItems(ImDrawList* dl, const ImVec2& pos, float width, const Tab& tab,
                   float scroll, float viewTop, float viewBottom, float dt);
    void drawFooter(ImDrawList* dl, const ImVec2& pos, float width, float height);
    void drawResizeGrip(ImDrawList* dl, const ImVec2& corner, bool enabled);
    void drawHiddenWidget(float dt);

    bool toggleWidget(const char* id, const Rect& r, float anim);
    bool sliderWidget(const char* id, const char* key, const Rect& r, int lo, int hi,
                      int& value, float dt);
    int  radioWidget(const char* id, const char* key, const Rect& r, const std::vector<std::string>& opts,
                     int value, bool& changed, float dt);
    void label(ImDrawList* dl, const ImVec2& pos, ImU32 col, const char* text, float size);
    void labelMedium(ImDrawList* dl, const ImVec2& pos, ImU32 col, const char* text, float size);
    ImVec2 textSize(const char* text, float size);
    ImVec2 textSizeMedium(const char* text, float size);
    float effScale() const;
    void resetAllSettings();
    void savePreset();
    void loadPreset();
    void setToast(const char* text);
    void drawHexKeypad(ImDrawList* dl, const ImVec2& pMin, const ImVec2& pMax, float dt);

    PanelModel model_;
    State state_;
    ConfigSink& sink_;
    Textures tex_;
    bool visible_ = true;
    float scale_ = 1.0f;
    float uiScale_ = 1.0f;        // smoothed MENU::SCALE multiplier
    float panelOpacity_ = 0.92f;  // smoothed MENU::ALPHA multiplier
    bool bridgeOn_ = false;
    bool moduleOn_ = false;
    int themeIdx_ = -1;           // -1 = not applied yet
    int lastAccentCustom_ = -1;   // detects Custom Accent on/off transitions
    bool bgAnim_ = true;
    float bgSpeed_ = 0.55f;
    int animQuality_ = 2;         // 0 Low, 1 Medium, 2 High
    int bgQuality_ = 3;           // 0 Off, 1 Low, 2 Medium, 3 High
    float animRate_ = 1.0f;       // transition-rate multiplier
    float parallaxX_ = 0.0f, parallaxY_ = 0.0f;
    std::string presetPath_;
    std::string toast_;
    float toastT_ = 0.0f;
    int activeTab_ = 0;
    float scroll_ = 0.0f;
    float scrollTarget_ = 0.0f;
    float anim_ = 0.0f;
    float fps_ = 0.0f;
    float realFps_ = 0.0f;

    ImVec2 panelPos_{0.0f, 0.0f};
    ImVec2 panelSize_{0.0f, 0.0f};
    bool layoutInit_ = false;
    bool scrollDragging_ = false;
    bool sliderActive_ = false;
    ImVec2 pressStart_{-1.0f, -1.0f};
    float scrollDragLastY_ = 0.0f;

    float appear_ = 0.0f;         // 0 -> 1 fade-in when the overlay appears
    float hideHover_ = 0.0f;      // hide button hover/press animation
    float lockHover_ = 0.0f;      // lock button hover animation
    bool locked_ = false;         // panel position/size locked
    float tabSlide_ = 0.0f;       // animated tab index for the sliding pill
    bool  tabSlideInit_ = false;
    ImVec2 hideBtnCenter_{0.0f, 0.0f};

    // Inertial scrolling
    float scrollDragVel_ = 0.0f;
    float flingVel_ = 0.0f;

    // FPS sparkline history (ring buffer, sampled every ~0.12 s)
    static constexpr int kFpsHist = 48;
    float fpsHist_[kFpsHist] = {};
    int fpsHead_ = 0;
    int fpsCount_ = 0;
    float fpsHistTimer_ = 0.0f;

    std::unordered_map<std::string, float> toggleAnim_;
    std::unordered_map<int, float> cardAnim_;
    std::unordered_map<std::string, float> radioSlide_;
    std::unordered_map<std::string, float> sliderAnim_;
    std::unordered_map<std::string, float> buttonHover_;
    std::unordered_map<std::string, float> buttonPress_;
    std::unordered_map<int, float> tabAnim_;
    std::unordered_map<int, float> tabHover_;
    bool hexOpen_ = false;
    char hexEdit_[8] = "A4FF20";

    // hidden panel state: hidden_ is the target, hiddenAnim_ the eased blend
    bool hidden_ = false;
    float hiddenAnim_ = 0.0f;     // 0 = panel shown, 1 = floating logo
    ImVec2 hiddenPos_{0.0f, 0.0f};
    bool hiddenPosInit_ = false;
    bool hiddenArm_ = false;
    bool logoActive_ = false;
    bool logoDragArmed_ = false;
    bool logoSnap_ = false;
    float logoSnapX_ = 0.0f;
    ImVec2 logoGrabOffset_{0.0f, 0.0f};
    ImVec2 logoPressPos_{0.0f, 0.0f};
    ImVec2 grabOffset_{0.0f, 0.0f};

    bool touchValid_ = false;
    float touchX1_ = 0.0f, touchY1_ = 0.0f, touchX2_ = 0.0f, touchY2_ = 0.0f;
};

bool loadFonts(float density, const char* mediumPath = nullptr);
ImFont* UiFont(float px, bool medium = false);
ImU32 UiThemeAccent(int a);
ImU32 UiThemeAccentBright(int a);
ImU32 UiThemeAccentDim(int a);

} // namespace lm
