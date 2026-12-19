#include "lm_ui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace lm {

namespace {

// Theme palettes. MENU::THEME selects one of these at runtime; every draw
// function reads the active palette so a theme switch is instant.
struct ThemePalette {
    ImU32 panelBase, card, cardHover, segBg, accentTxt, iceSoft;
    ImU32 trackOff, accent, accentBright, accentDim, headerBg, glow;
    ImU32 sheenTop, dark, knobOff;
};

const ThemePalette kThemes[] = {
    // 0 Lime (RYZO-style bright green, default)
    {IM_COL32(17,22,24,250), IM_COL32(26,34,31,255), IM_COL32(33,44,38,255),
     IM_COL32(20,28,26,255), IM_COL32(196,224,170,255), IM_COL32(230,255,200,255),
     IM_COL32(44,60,50,255), IM_COL32(164,255,32,255), IM_COL32(198,255,96,255),
     IM_COL32(118,196,12,255), IM_COL32(22,31,28,255), IM_COL32(70,120,38,255),
     IM_COL32(34,50,36,255), IM_COL32(11,17,14,255), IM_COL32(210,220,205,255)},
    // 1 Ice (original)
    {IM_COL32(10,12,17,250), IM_COL32(18,22,30,255), IM_COL32(23,28,38,255),
     IM_COL32(12,15,22,255), IM_COL32(176,192,212,255), IM_COL32(206,240,255,255),
     IM_COL32(38,45,58,255), IM_COL32(126,224,255,255), IM_COL32(170,238,255,255),
     IM_COL32(126,200,255,255), IM_COL32(19,24,34,255), IM_COL32(52,68,94,255),
     IM_COL32(30,39,56,255), IM_COL32(11,15,22,255), IM_COL32(198,207,221,255)},
    // 2 Emerald
    {IM_COL32(8,14,12,250), IM_COL32(16,26,23,255), IM_COL32(21,34,30,255),
     IM_COL32(10,19,16,255), IM_COL32(170,205,190,255), IM_COL32(209,250,229,255),
     IM_COL32(35,52,46,255), IM_COL32(52,211,153,255), IM_COL32(110,231,183,255),
     IM_COL32(16,185,129,255), IM_COL32(14,24,21,255), IM_COL32(40,80,66,255),
     IM_COL32(25,44,38,255), IM_COL32(9,16,14,255), IM_COL32(205,215,210,255)},
    // 3 Violet
    {IM_COL32(12,10,18,250), IM_COL32(22,18,32,255), IM_COL32(28,23,41,255),
     IM_COL32(15,12,23,255), IM_COL32(192,182,220,255), IM_COL32(237,233,254,255),
     IM_COL32(46,39,64,255), IM_COL32(168,139,250,255), IM_COL32(196,181,253,255),
     IM_COL32(139,92,246,255), IM_COL32(20,16,29,255), IM_COL32(64,52,100,255),
     IM_COL32(38,30,58,255), IM_COL32(14,11,21,255), IM_COL32(210,205,225,255)},
    // 4 Sunset
    {IM_COL32(16,11,8,250), IM_COL32(28,20,14,255), IM_COL32(36,26,18,255),
     IM_COL32(20,14,10,255), IM_COL32(215,190,170,255), IM_COL32(255,237,213,255),
     IM_COL32(58,44,32,255), IM_COL32(251,146,60,255), IM_COL32(253,186,116,255),
     IM_COL32(234,88,12,255), IM_COL32(26,18,12,255), IM_COL32(95,62,38,255),
     IM_COL32(52,36,24,255), IM_COL32(13,9,7,255), IM_COL32(225,215,205,255)},
    // 5 Rose
    {IM_COL32(16,10,13,250), IM_COL32(28,18,22,255), IM_COL32(36,23,29,255),
     IM_COL32(20,13,17,255), IM_COL32(215,180,188,255), IM_COL32(255,228,230,255),
     IM_COL32(58,38,45,255), IM_COL32(251,113,133,255), IM_COL32(253,164,175,255),
     IM_COL32(225,29,72,255), IM_COL32(26,17,21,255), IM_COL32(95,50,62,255),
     IM_COL32(52,30,38,255), IM_COL32(13,8,11,255), IM_COL32(225,205,210,255)},
    // 6 Gold
    {IM_COL32(14,13,8,250), IM_COL32(25,23,14,255), IM_COL32(33,30,18,255),
     IM_COL32(18,17,10,255), IM_COL32(210,198,160,255), IM_COL32(254,249,195,255),
     IM_COL32(52,48,28,255), IM_COL32(250,204,21,255), IM_COL32(253,224,71,255),
     IM_COL32(202,138,4,255), IM_COL32(23,21,13,255), IM_COL32(82,74,32,255),
     IM_COL32(46,42,22,255), IM_COL32(12,11,7,255), IM_COL32(220,215,195,255)},
    // 7 Mono
    {IM_COL32(10,10,10,250), IM_COL32(20,20,20,255), IM_COL32(28,28,28,255),
     IM_COL32(14,14,14,255), IM_COL32(200,200,200,255), IM_COL32(240,240,240,255),
     IM_COL32(48,48,48,255), IM_COL32(255,255,255,255), IM_COL32(255,255,255,255),
     IM_COL32(180,180,180,255), IM_COL32(22,22,22,255), IM_COL32(70,70,70,255),
     IM_COL32(40,40,40,255), IM_COL32(12,12,12,255), IM_COL32(200,200,200,255)},
};
const char* kThemeNames[] = {"Lime", "Ice", "Emerald", "Violet", "Sunset", "Rose", "Gold", "Mono"};
constexpr int kThemeCount = static_cast<int>(sizeof(kThemes) / sizeof(kThemes[0]));
ThemePalette gTheme = kThemes[0];

inline ImU32 withA(ImU32 c, int a) {
    return (c & 0x00ffffffu) | (static_cast<ImU32>(a & 0xff) << 24);
}
inline ImU32 Accent(int a) { return withA(gTheme.accent, a); }
inline ImU32 AccentBright(int a) { return withA(gTheme.accentBright, a); }
inline ImU32 AccentDim(int a) { return withA(gTheme.accentDim, a); }
inline ImU32 AccentTxt(int a) { return withA(gTheme.accentTxt, a); }
inline ImU32 IceSoft(int a) { return withA(gTheme.iceSoft, a); }
inline ImU32 KnobOff(int a) { return withA(gTheme.knobOff, a); }

ImU32 mixWhiteRgb(int r, int g, int b, float t) {
    return IM_COL32(
        static_cast<int>(r + (255 - r) * t),
        static_cast<int>(g + (255 - g) * t),
        static_cast<int>(b + (255 - b) * t), 255);
}
ImU32 scaleRgb(int r, int g, int b, float f) {
    return IM_COL32(static_cast<int>(r * f), static_cast<int>(g * f),
                    static_cast<int>(b * f), 255);
}

constexpr ImU32 kColText         = IM_COL32(248, 250, 255, 255);
constexpr ImU32 kColDim          = IM_COL32(148, 160, 178, 255);
constexpr ImU32 kColFaint        = IM_COL32(116, 128, 146, 255);
constexpr ImU32 kColHairline     = IM_COL32(255, 255, 255, 14);

constexpr float kPi = 3.14159265358979f;
constexpr float kHideDur = 0.32f;
constexpr float kShowDur = 0.38f;

ImTextureID toTex(unsigned id) {
    return static_cast<ImTextureID>(static_cast<uintptr_t>(id));
}

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

float lerpf(float a, float b, float t) { return a + (b - a) * t; }

ImU32 lerpColor(ImU32 a, ImU32 b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    const int ar = (a >> 0) & 0xff, ag = (a >> 8) & 0xff, ab = (a >> 16) & 0xff, aa = (a >> 24) & 0xff;
    const int br = (b >> 0) & 0xff, bg = (b >> 8) & 0xff, bb = (b >> 16) & 0xff, ba = (b >> 24) & 0xff;
    const int r = static_cast<int>(ar + (br - ar) * t);
    const int g = static_cast<int>(ag + (bg - ag) * t);
    const int bl = static_cast<int>(ab + (bb - ab) * t);
    const int al = static_cast<int>(aa + (ba - aa) * t);
    return IM_COL32(r, g, bl, al);
}

float smooth01(float e0, float e1, float x) {
    const float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float easeOutCubic(float t) {
    t = clampf(t, 0.0f, 1.0f);
    const float u = 1.0f - t;
    return 1.0f - u * u * u;
}

float easeInOutCubic(float t) {
    t = clampf(t, 0.0f, 1.0f);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

// Frame-rate independent exponential approach with a snap threshold.
float approach(float& v, float target, float rate, float dt) {
    const float k = 1.0f - std::exp(-rate * dt);
    v += (target - v) * k;
    if (std::fabs(target - v) < 0.0015f) v = target;
    return v;
}

// Scale/fade every vertex added to the drawlist since vtxStart, around pivot.
// Used to animate the whole panel (shrink toward the floating logo, fade in/out)
// without touching any widget layout math.
void applyVtxTransform(ImDrawList* dl, int vtxStart, const ImVec2& pivot, float scale,
                       float alpha, const ImVec2& shift) {
    if (!dl) return;
    const int n = dl->VtxBuffer.Size;
    const float a = clampf(alpha, 0.0f, 1.0f);
    for (int i = vtxStart; i < n; ++i) {
        ImDrawVert& v = dl->VtxBuffer[i];
        v.pos.x = pivot.x + (v.pos.x - pivot.x) * scale + shift.x;
        v.pos.y = pivot.y + (v.pos.y - pivot.y) * scale + shift.y;
        const unsigned col = v.col;
        const unsigned ca = (col >> 24) & 0xffu;
        const unsigned na = static_cast<unsigned>(static_cast<float>(ca) * a) & 0xffu;
        v.col = (col & 0x00ffffffu) | (na << 24);
    }
}

// Fonts are rasterised at every integer pixel size the UI uses (8..30 px),
// so text is drawn 1:1 from the atlas instead of being resampled from a
// single oversized font, which is what made the panel look soft.
std::vector<ImFont*> gFonts;
std::vector<ImFont*> gFontsMedium;

ImFont* nearestFontFrom(const std::vector<ImFont*>& list, float px) {
    if (list.empty()) return nullptr;
    ImFont* best = list[0];
    float bestD = std::fabs(best->FontSize - px);
    for (ImFont* f : list) {
        const float d = std::fabs(f->FontSize - px);
        if (d < bestD) { bestD = d; best = f; }
    }
    return best;
}

ImFont* nearestFont(float px) {
    if (gFonts.empty()) return nullptr;
    ImFont* best = gFonts[0];
    float bestD = std::fabs(best->FontSize - px);
    for (ImFont* f : gFonts) {
        const float d = std::fabs(f->FontSize - px);
        if (d < bestD) { bestD = d; best = f; }
    }
    return best;
}

ImFont* nearestFontMedium(float px) {
    return nearestFontFrom(gFontsMedium, px);
}

float itemHeight(const MenuItem& it, float s) {
    if (it.type == ItemType::Header) return 32.0f * s;
    if (it.type == ItemType::Radio) return (it.options.size() > 4 ? 132.0f : 88.0f) * s;
    return 68.0f * s;
}

bool simpleModeOn(const State& st) {
    auto it = st.values.find("MENU::SIMPLE_UI");
    return it == st.values.end() || it->second != 0;
}

void fadeVtx(ImDrawList* dl, int start, float alpha) {
    if (!dl) return;
    for (int i = start; i < dl->VtxBuffer.Size; ++i) {
        ImDrawVert& v = dl->VtxBuffer[i];
        const unsigned col = v.col;
        const unsigned a = (col >> 24) & 0xffu;
        const unsigned na = static_cast<unsigned>(static_cast<float>(a) * alpha) & 0xffu;
        v.col = (col & 0x00ffffffu) | (na << 24);
    }
}

bool IconTextureFor(const Textures& tex, const char* name, unsigned* out) {
    if (!name || !*name) return false;
    auto it = tex.icons.find(name);
    if (it == tex.icons.end() || it->second == 0) return false;
    if (out) *out = it->second;
    return true;
}

std::string cardIconName(const std::string& key) {
    // Icons follow WindUI's Lucide pack (see tools/gen_icons.py).
    if (key == "AIM::ENABLE") return "icon_target.png";
    if (key == "AIM::SHOW_FOV") return "icon_scan.png";
    if (key == "AIM::FOV") return "icon_aim.png";
    if (key == "AIM::SMOOTH") return "icon_gauge.png";
    if (key == "AIM::TARGET") return "icon_locate.png";
    if (key == "ESP::ENABLE") return "icon_eye.png";
    if (key == "ESP::BOX") return "icon_box.png";
    if (key == "ESP::LINE") return "icon_line.png";
    if (key == "ESP::NAME") return "icon_info.png";
    if (key == "ESP::HEALTH") return "icon_health.png";
    if (key == "ESP::DISTANCE") return "icon_dist.png";
    if (key == "ESP::MAX_DIST") return "icon_radar.png";
    if (key == "HUD::FPS") return "icon_activity.png";
    if (key == "HUD::ENEMIES") return "icon_skull.png";
    if (key == "HUD::CROSSHAIR") return "icon_crosshair.png";
    if (key == "HUD::WATERMARK") return "icon_info.png";
    if (key == "MENU::ALPHA") return "icon_eye.png";
    if (key == "MENU::SCALE") return "icon_sliders.png";
    if (key == "MENU::LOCK") return "icon_lock.png";
    if (key == "MENU::RESET") return "icon_refresh.png";
    if (key == "MENU::THEME") return "icon_palette.png";
    if (key == "MENU::BG_ANIM") return "icon_power.png";
    if (key == "MENU::BG_SPEED") return "icon_gauge.png";
    if (key == "MENU::ANIM_QUALITY") return "icon_activity.png";
    if (key == "MENU::BG_QUALITY") return "icon_layers.png";
    if (key == "MENU::ACCENT_CUSTOM" || key == "MENU::ACCENT_R" ||
        key == "MENU::ACCENT_G" || key == "MENU::ACCENT_B") return "icon_sliders.png";
    if (key == "MENU::ACCENT_COLOR") return std::string();
    if (key == "MENU::SAVE_PRESET") return "icon_save.png";
    if (key == "MENU::LOAD_PRESET") return "icon_folder.png";
    if (key == "MENU::SIMPLE_UI") return "icon_check.png";
    if (key.rfind("AIM::", 0) == 0) return "icon_target.png";
    if (key.rfind("ESP::", 0) == 0) return "icon_eye.png";
    if (key.rfind("HUD::", 0) == 0) return "icon_hud.png";
    if (key.rfind("MENU::", 0) == 0) return "icon_set.png";
    return std::string();
}

} // namespace

ImFont* UiFont(float px, bool medium) {
    const float r = std::round(px);
    ImFont* f = medium ? nearestFontMedium(r) : nearestFont(r);
    return f ? f : ImGui::GetFont();
}

ImU32 UiThemeAccent(int a) { return Accent(a); }
ImU32 UiThemeAccentBright(int a) { return AccentBright(a); }
ImU32 UiThemeAccentDim(int a) { return AccentDim(a); }

Ui::Ui(PanelModel model, State state, ConfigSink& sink)
    : model_(std::move(model)), state_(std::move(state)), sink_(sink) {
    applyModelDefaults(model_, state_);
}

float Ui::effScale() const {
    return clampf(scale_ * uiScale_, 0.6f, 1.6f);
}

void Ui::resetAllSettings() {
    for (const auto& tab : model_.tabs) {
        for (const auto& it : tab.items) {
            if (it.key.empty()) continue;
            state_.values[it.key] = it.defValue;
        }
    }
    pushAllToSink(model_, state_, sink_);
}

void Ui::setToast(const char* text) {
    toast_ = text ? text : "";
    toastT_ = 2.4f;
}

void Ui::savePreset() {
    if (presetPath_.empty()) { setToast("Preset path unavailable"); return; }
    FILE* f = fopen(presetPath_.c_str(), "w");
    if (!f) { setToast("Save failed"); return; }
    for (const auto& kv : state_.values) {
        fprintf(f, "%s=%d\n", kv.first.c_str(), kv.second);
    }
    fclose(f);
    setToast("Theme preset saved");
}

void Ui::loadPreset() {
    if (presetPath_.empty()) { setToast("Preset path unavailable"); return; }
    FILE* f = fopen(presetPath_.c_str(), "r");
    if (!f) { setToast("No preset saved yet"); return; }
    std::unordered_map<std::string, int> vals;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        int v = 0;
        if (std::sscanf(eq + 1, "%d", &v) == 1) vals[line] = v;
    }
    fclose(f);
    int applied = 0;
    for (const auto& tab : model_.tabs) {
        for (const auto& it : tab.items) {
            if (it.key.empty()) continue;
            auto found = vals.find(it.key);
            if (found == vals.end()) continue;
            int v = found->second;
            if (it.type == ItemType::Toggle) v = v != 0 ? 1 : 0;
            else if (it.type == ItemType::Seekbar || it.type == ItemType::Radio) {
                v = clampi(v, it.minValue, it.maxValue);
            } else continue;
            state_.values[it.key] = v;
            ++applied;
        }
    }
    if (applied == 0) { setToast("Preset has no matching settings"); return; }
    pushAllToSink(model_, state_, sink_);
    setToast("Theme preset loaded");
}

void Ui::drawHexKeypad(ImDrawList* dl, const ImVec2& pMin, const ImVec2& pMax, float dt) {
    (void)dt;
    if (!hexOpen_) return;
    const float s = effScale();
    const float pw = 300.0f * s;
    const float ph = 338.0f * s;
    const float cx = (pMin.x + pMax.x) * 0.5f;
    const float cy = (pMin.y + pMax.y) * 0.5f;
    const Rect box(ImVec2(cx - pw * 0.5f, cy - ph * 0.5f),
                   ImVec2(cx + pw * 0.5f, cy + ph * 0.5f));
    dl->AddRectFilled(pMin, pMax, IM_COL32(0, 0, 0, 120), 22.0f * s);
    dl->AddRectFilled(box.Min, box.Max, withA(gTheme.headerBg, 255), 14.0f * s);
    dl->AddRect(box.Min, box.Max, AccentBright(130), 14.0f * s, 0, 1.2f * s);

    const float fs = 14.0f * s;
    labelMedium(dl, ImVec2(box.Min.x + 16.0f * s, box.Min.y + 12.0f * s),
                kColText, "Accent HEX", fs);

    // Close button (X) top-right.
    const Rect closeRect(ImVec2(box.Max.x - 38.0f * s, box.Min.y + 8.0f * s),
                         ImVec2(box.Max.x - 8.0f * s, box.Min.y + 38.0f * s));
    dl->AddRectFilled(closeRect.Min, closeRect.Max, IM_COL32(255, 255, 255, 12), 8.0f * s);
    dl->AddRect(closeRect.Min, closeRect.Max, IM_COL32(255, 255, 255, 50), 8.0f * s, 0, 1.0f);
    {
        const float ccx = closeRect.GetCenter().x, ccy = closeRect.GetCenter().y;
        dl->AddLine(ImVec2(ccx - 5.0f * s, ccy - 5.0f * s), ImVec2(ccx + 5.0f * s, ccy + 5.0f * s),
                    kColText, 1.8f * s);
        dl->AddLine(ImVec2(ccx + 5.0f * s, ccy - 5.0f * s), ImVec2(ccx - 5.0f * s, ccy + 5.0f * s),
                    kColText, 1.8f * s);
    }
    ImGui::PushID(950);
    ImGui::SetCursorScreenPos(closeRect.Min);
    ImGui::InvisibleButton("##hexclose", ImVec2(closeRect.GetWidth(), closeRect.GetHeight()));
    if (ImGui::IsItemClicked()) hexOpen_ = false;
    ImGui::PopID();

    // Current value field.
    const Rect field(ImVec2(box.Min.x + 16.0f * s, box.Min.y + 42.0f * s),
                     ImVec2(box.Max.x - 16.0f * s, box.Min.y + 82.0f * s));
    dl->AddRectFilled(field.Min, field.Max, withA(gTheme.dark, 220), 9.0f * s);
    dl->AddRect(field.Min, field.Max, AccentBright(100), 9.0f * s, 0, 1.0f);
    char shown[16];
    if (hexEdit_[0]) std::snprintf(shown, sizeof(shown), "#%s", hexEdit_);
    else std::snprintf(shown, sizeof(shown), "#------");
    const ImVec2 sts = textSizeMedium(shown, 18.0f * s);
    labelMedium(dl, ImVec2(field.GetCenter().x - sts.x * 0.5f, field.GetCenter().y - sts.y * 0.5f),
                kColText, shown, 18.0f * s);

    const float gap = 6.0f * s;
    const float keyW = (field.GetWidth() - gap * 3.0f) / 4.0f;
    const float keyH = 42.0f * s;
    const float startY = field.Max.y + 10.0f * s;
    static const char kKeys[] = "0123456789ABCDEF";
    for (int i = 0; i < 16; ++i) {
        const int row = i / 4, col = i % 4;
        const Rect kr(ImVec2(field.Min.x + static_cast<float>(col) * (keyW + gap),
                             startY + static_cast<float>(row) * (keyH + gap)),
                      ImVec2(field.Min.x + static_cast<float>(col) * (keyW + gap) + keyW,
                             startY + static_cast<float>(row) * (keyH + gap) + keyH));
        ImGui::PushID(960 + i);
        ImGui::SetCursorScreenPos(kr.Min);
        ImGui::InvisibleButton("##hexkey", ImVec2(kr.GetWidth(), kr.GetHeight()));
        const bool hov = ImGui::IsItemHovered();
        const bool clk = ImGui::IsItemClicked();
        ImGui::PopID();
        dl->AddRectFilled(kr.Min, kr.Max, hov ? Accent(70) : withA(gTheme.card, 255), 9.0f * s);
        dl->AddRect(kr.Min, kr.Max, hov ? AccentBright(170) : IM_COL32(255, 255, 255, 34),
                    9.0f * s, 0, 1.0f);
        char kb[2] = {kKeys[i], '\0'};
        const ImVec2 ks = textSizeMedium(kb, 16.0f * s);
        labelMedium(dl, ImVec2(kr.GetCenter().x - ks.x * 0.5f, kr.GetCenter().y - ks.y * 0.5f),
                    kColText, kb, 16.0f * s);
        if (clk) {
            const size_t len = std::strlen(hexEdit_);
            if (len < 6) {
                hexEdit_[len] = kKeys[i];
                hexEdit_[len + 1] = '\0';
            }
        }
    }

    const float bottomY = startY + 4.0f * (keyH + gap) + 2.0f * s;
    const float bw = (field.GetWidth() - gap * 2.0f) / 3.0f;
    const char* labels[3] = {"DEL", "CLEAR", "APPLY"};
    for (int i = 0; i < 3; ++i) {
        const Rect br(ImVec2(field.Min.x + static_cast<float>(i) * (bw + gap), bottomY),
                      ImVec2(field.Min.x + static_cast<float>(i) * (bw + gap) + bw, bottomY + keyH));
        ImGui::PushID(980 + i);
        ImGui::SetCursorScreenPos(br.Min);
        ImGui::InvisibleButton("##hexact", ImVec2(br.GetWidth(), br.GetHeight()));
        const bool hov = ImGui::IsItemHovered();
        const bool clk = ImGui::IsItemClicked();
        ImGui::PopID();
        const bool apply = (i == 2);
        const bool canApply = apply && std::strlen(hexEdit_) == 6;
        const ImU32 bg = apply
            ? (canApply ? lerpColor(gTheme.accent, gTheme.accentBright, hov ? 0.6f : 0.0f)
                        : withA(gTheme.trackOff, 255))
            : (hov ? Accent(60) : withA(gTheme.card, 255));
        dl->AddRectFilled(br.Min, br.Max, bg, 9.0f * s);
        dl->AddRect(br.Min, br.Max,
                    apply ? withA(gTheme.accentBright, canApply ? 170 : 50) : IM_COL32(255, 255, 255, 34),
                    9.0f * s, 0, 1.0f);
        const ImVec2 ls = textSizeMedium(labels[i], 12.5f * s);
        labelMedium(dl, ImVec2(br.GetCenter().x - ls.x * 0.5f, br.GetCenter().y - ls.y * 0.5f),
                    apply ? (canApply ? withA(gTheme.dark, 255) : kColDim) : kColText,
                    labels[i], 12.5f * s);
        if (!clk) continue;
        if (i == 0) {
            const size_t len = std::strlen(hexEdit_);
            if (len > 0) hexEdit_[len - 1] = '\0';
        } else if (i == 1) {
            hexEdit_[0] = '\0';
        } else if (canApply) {
            int r = 0, g = 0, b = 0;
            int vals[6];
            for (int k = 0; k < 6; ++k) {
                const char c = hexEdit_[k];
                int d = 0;
                if (c >= '0' && c <= '9') d = c - '0';
                else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
                else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
                vals[k] = d;
            }
            r = vals[0] * 16 + vals[1];
            g = vals[2] * 16 + vals[3];
            b = vals[4] * 16 + vals[5];
            state_.values["MENU::ACCENT_R"] = r;
            state_.values["MENU::ACCENT_G"] = g;
            state_.values["MENU::ACCENT_B"] = b;
            if (state_.values["MENU::ACCENT_CUSTOM"] == 0) {
                state_.values["MENU::ACCENT_CUSTOM"] = 1;
                sink_.onToggle("MENU::ACCENT_CUSTOM", true);
            }
            sink_.onSlider("MENU::ACCENT_R", r);
            sink_.onSlider("MENU::ACCENT_G", g);
            sink_.onSlider("MENU::ACCENT_B", b);
            char msg[32];
            std::snprintf(msg, sizeof(msg), "Accent #%s", hexEdit_);
            setToast(msg);
            hexOpen_ = false;
        }
    }
}

void Ui::setVisible(bool v) {
    if (v && !visible_) {
        appear_ = 0.0f;
        tabSlideInit_ = false;
        hidden_ = false;
        hiddenAnim_ = 0.0f;
        hiddenArm_ = false;
        logoActive_ = false;
        logoDragArmed_ = false;
        logoSnap_ = false;
        scrollDragging_ = false;
        sliderActive_ = false;
        pressStart_ = ImVec2(-1.0f, -1.0f);
        flingVel_ = 0.0f;
    }
    visible_ = v;
}

bool loadFonts(float density, const char* mediumPath) {
    (void)density;
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    gFonts.clear();
    gFontsMedium.clear();
    static const char* kRegular[] = {
        "/system/fonts/Roboto-Regular.ttf",
        "/system/fonts/RobotoStatic-Regular.ttf",
        "/system/fonts/NotoSans-Regular.ttf",
        "/system/fonts/DroidSans.ttf",
    };
    static const ImWchar kRanges[] = {0x20, 0x7E, 0};
    auto loadStack = [&](const char* path, std::vector<ImFont*>& out) -> bool {
        if (!path || !*path) return false;
        FILE* probe = fopen(path, "rb");
        if (!probe) return false;
        fclose(probe);
        std::vector<ImFont*> tmp;
        tmp.reserve(32);
        for (int px = 8; px <= 38; ++px) {
            ImFontConfig cfg;
            cfg.OversampleH = 1;
            cfg.OversampleV = 1;
            cfg.PixelSnapH = true;
            ImFont* font = io.Fonts->AddFontFromFileTTF(path, static_cast<float>(px), &cfg, kRanges);
            if (!font) return false;
            tmp.push_back(font);
        }
        out = std::move(tmp);
        return true;
    };
    bool regularOk = false;
    for (const char* p : kRegular) {
        if (loadStack(p, gFonts)) { regularOk = true; break; }
    }
    if (!regularOk) {
        io.Fonts->Clear();
        gFonts.clear();
        io.Fonts->AddFontDefault();
        io.Fonts->Build();
        gFontsMedium.clear();
        return false;
    }
    bool mediumOk = loadStack(mediumPath, gFontsMedium);
    if (!mediumOk) mediumOk = loadStack("/system/fonts/Roboto-Medium.ttf", gFontsMedium);
    if (!mediumOk) gFontsMedium = gFonts; // fallback: same weight, still no blur
    io.Fonts->Build();
    return true;
}

void Ui::label(ImDrawList* dl, const ImVec2& pos, ImU32 col, const char* text, float size) {
    const float px = std::round(size);
    ImFont* f = nearestFont(px);
    const ImVec2 snapped(std::floor(pos.x + 0.5f), std::floor(pos.y + 0.5f));
    if (f) {
        dl->AddText(f, f->FontSize, snapped, col, text);
    } else {
        dl->AddText(ImGui::GetFont(), px, snapped, col, text);
    }
}

ImVec2 Ui::textSize(const char* text, float size) {
    const float px = std::round(size);
    ImFont* f = nearestFont(px);
    if (f) return f->CalcTextSizeA(f->FontSize, FLT_MAX, 0.0f, text);
    return ImGui::GetFont()->CalcTextSizeA(px, FLT_MAX, 0.0f, text);
}

void Ui::labelMedium(ImDrawList* dl, const ImVec2& pos, ImU32 col, const char* text, float size) {
    const float px = std::round(size);
    ImFont* f = nearestFontMedium(px);
    const ImVec2 snapped(std::floor(pos.x + 0.5f), std::floor(pos.y + 0.5f));
    if (f) dl->AddText(f, f->FontSize, snapped, col, text);
    else if (ImFont* rf = nearestFont(px)) dl->AddText(rf, rf->FontSize, snapped, col, text);
    else dl->AddText(ImGui::GetFont(), px, snapped, col, text);
}

ImVec2 Ui::textSizeMedium(const char* text, float size) {
    const float px = std::round(size);
    ImFont* f = nearestFontMedium(px);
    if (f) return f->CalcTextSizeA(f->FontSize, FLT_MAX, 0.0f, text);
    return textSize(text, size);
}

bool Ui::toggleWidget(const char* id, const Rect& r, float anim) {
    ImGui::PushID(id);
    ImGui::SetCursorScreenPos(r.Min);
    ImGui::InvisibleButton("##sw", ImVec2(r.GetWidth(), r.GetHeight()));
    const bool clicked = ImGui::IsItemClicked();
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float s = effScale();
    const float t = clampf(anim, 0.0f, 1.0f);
    const float rad = 5.5f * s;
    if (t > 0.01f) {
        dl->AddRectFilled(ImVec2(r.Min.x - 3.0f * s, r.Min.y - 3.0f * s),
                          ImVec2(r.Max.x + 3.0f * s, r.Max.y + 3.0f * s),
                          Accent(static_cast<int>(24.0f * t)), rad + 2.0f * s);
    }
    dl->AddRectFilled(r.Min, r.Max, lerpColor(gTheme.trackOff, gTheme.accent, t), rad);
    dl->AddRect(r.Min, r.Max,
                lerpColor(withA(gTheme.accent, 100 + static_cast<int>(30.0f * hovered)),
                          gTheme.accentBright, t), rad, 0, 1.4f * s);
    if (t > 0.05f) {
        const ImVec2 a(r.Min.x + r.GetWidth() * 0.22f, r.Min.y + r.GetHeight() * 0.52f);
        const ImVec2 b(r.Min.x + r.GetWidth() * 0.42f, r.Min.y + r.GetHeight() * 0.72f);
        const ImVec2 c(r.Min.x + r.GetWidth() * 0.78f, r.Min.y + r.GetHeight() * 0.30f);
        const ImU32 checkCol = withA(gTheme.dark, static_cast<int>(255.0f * t));
        dl->AddLine(a, b, checkCol, 2.2f * s);
        dl->AddLine(b, c, checkCol, 2.2f * s);
    }
    return clicked;
}

bool Ui::sliderWidget(const char* id, const char* key, const Rect& r, int lo, int hi, int& value, float dt) {
    ImGui::PushID(id);
    ImGui::SetCursorScreenPos(r.Min);
    ImGui::InvisibleButton("##sl", ImVec2(r.GetWidth(), r.GetHeight()));
    const bool active = ImGui::IsItemActive();
    const bool hovered = ImGui::IsItemHovered();
    if (active) sliderActive_ = true;
    bool changed = false;
    if (active && hi > lo) {
        const float f = clampf((ImGui::GetIO().MousePos.x - r.Min.x) / r.GetWidth(), 0.0f, 1.0f);
        const int nv = lo + static_cast<int>(std::lround(f * static_cast<float>(hi - lo)));
        if (nv != value) { value = nv; changed = true; }
    }
    ImGui::PopID();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float s = effScale();
    auto itAnim = sliderAnim_.find(key ? key : id);
    if (itAnim == sliderAnim_.end()) {
        itAnim = sliderAnim_.emplace(key ? key : id, static_cast<float>(value)).first;
    }
    float& shown = itAnim->second;
    shown = approach(shown, static_cast<float>(value), 18.0f * animRate_, dt);
    const float frac = hi > lo ? clampf((shown - static_cast<float>(lo)) /
                                        static_cast<float>(hi - lo), 0.0f, 1.0f) : 0.0f;
    const float cy = r.GetCenter().y;
    const float trackH = 6.0f * s;
    const ImVec2 tMin(r.Min.x, cy - trackH * 0.5f);
    const ImVec2 tMax(r.Max.x, cy + trackH * 0.5f);
    dl->AddRectFilled(tMin, tMax, gTheme.trackOff, trackH * 0.5f);
    dl->AddRect(tMin, tMax, IM_COL32(255, 255, 255, 14), trackH * 0.5f, 0, 1.0f);

    const float fillX = r.Min.x + r.GetWidth() * frac;
    if (fillX > r.Min.x + 1.0f) {
        dl->AddRectFilled(tMin, ImVec2(fillX, tMax.y), Accent(255), trackH * 0.5f);
        dl->AddRectFilled(ImVec2(r.Min.x, cy - 1.6f * s), ImVec2(fillX - 2.0f * s, cy - 0.6f * s),
                          IceSoft(190), 0.5f * s);
    }
    const float kr = (active || hovered ? 11.0f : 9.0f) * s;
    const ImVec2 knob(fillX, cy);
    if (active || hovered) {
        dl->AddCircleFilled(knob, kr + 8.0f * s, Accent(34), 40);
    }
    dl->AddCircleFilled(ImVec2(knob.x, knob.y + 1.5f * s), kr, IM_COL32(0, 0, 0, 80), 40);
    dl->AddCircleFilled(knob, kr, IceSoft(255), 40);
    dl->AddCircleFilled(knob, kr * 0.36f, AccentDim(255), 24);
    return changed;
}

int Ui::radioWidget(const char* id, const char* key, const Rect& r,
                    const std::vector<std::string>& opts, int value, bool& changed, float dt) {
    changed = false;
    if (opts.empty()) return value;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float s = effScale();
    const float rad = 11.0f * s;
    dl->AddRectFilled(r.Min, r.Max, gTheme.segBg, rad);
    dl->AddRect(r.Min, r.Max, IM_COL32(255, 255, 255, 18), rad, 0, 1.0f);

    const float inset = 3.0f * s;
    const int n = static_cast<int>(opts.size());
    const int cols = n > 4 ? 4 : n;
    const int rows = (n + cols - 1) / cols;
    const float cellW = (r.GetWidth() - inset * 2.0f) / static_cast<float>(cols);
    const float cellH = (r.GetHeight() - inset * 2.0f) / static_cast<float>(rows);
    const float fs = 12.5f * s;

    std::string slideKey = key ? key : id;
    auto itSlide = radioSlide_.find(slideKey);
    if (itSlide == radioSlide_.end()) {
        itSlide = radioSlide_.emplace(slideKey, static_cast<float>(value)).first;
    }
    float& slide = itSlide->second;
    slide = approach(slide, static_cast<float>(value), 18.0f * animRate_, dt);

    auto cellRect = [&](int i) {
        const int row = i / cols;
        const int col = i % cols;
        const float x = r.Min.x + inset + static_cast<float>(col) * cellW;
        const float y = r.Min.y + inset + static_cast<float>(row) * cellH;
        return Rect(ImVec2(x, y), ImVec2(x + cellW - 2.0f * s, y + cellH - 2.0f * s));
    };

    if (rows == 1) {
        const float hx = r.Min.x + inset + slide * cellW;
        const Rect hi(ImVec2(hx, r.Min.y + inset),
                      ImVec2(hx + cellW - 2.0f * s, r.Min.y + inset + cellH - 2.0f * s));
        dl->AddRectFilled(hi.Min, hi.Max, IceSoft(255), 8.0f * s);
        dl->AddRect(hi.Min, hi.Max, IM_COL32(255, 255, 255, 160), 8.0f * s, 0, 1.0f);
    } else {
        const Rect hi = cellRect(clampi(value, 0, n - 1));
        dl->AddRectFilled(hi.Min, hi.Max, IceSoft(255), 8.0f * s);
        dl->AddRect(hi.Min, hi.Max, IM_COL32(255, 255, 255, 160), 8.0f * s, 0, 1.0f);
    }

    int out = value;
    for (int i = 0; i < n; ++i) {
        ImGui::PushID(id);
        ImGui::PushID(i);
        const Rect rr = cellRect(i);
        ImGui::SetCursorScreenPos(rr.Min);
        ImGui::InvisibleButton("##rb", ImVec2(rr.GetWidth(), rr.GetHeight()));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked() && out != i) { out = i; changed = true; }
        const float prox = rows == 1
                               ? clampf(1.0f - std::fabs(slide - static_cast<float>(i)), 0.0f, 1.0f)
                               : (i == value ? 1.0f : 0.0f);
        const ImU32 txt = lerpColor(hovered ? gTheme.accentTxt : kColDim,
                                    withA(gTheme.dark, 255), prox);
        const ImVec2 ts = textSizeMedium(opts[i].c_str(), fs);
        labelMedium(dl, ImVec2(rr.GetCenter().x - ts.x * 0.5f,
                               rr.GetCenter().y - ts.y * 0.5f),
                    txt, opts[i].c_str(), fs);
        ImGui::PopID();
        ImGui::PopID();
    }
    return out;
}

void Ui::drawHeader(ImDrawList* dl, const ImVec2& pos, float width, float height, float dt) {
    const float s = effScale();
    const Rect r(pos, ImVec2(pos.x + width, pos.y + height));
    const float rad = 16.0f * s;
    dl->AddRectFilled(r.Min, r.Max, gTheme.headerBg, rad);
    dl->AddRectFilledMultiColor(ImVec2(r.Min.x + rad * 0.5f, r.Min.y + 1.0f),
                                ImVec2(r.Max.x - rad * 0.5f, r.Min.y + height * 0.62f),
                                withA(gTheme.glow, 130), withA(gTheme.glow, 130),
                                withA(gTheme.headerBg, 0), withA(gTheme.headerBg, 0));
    if (tex_.header) {
        dl->AddImageRounded(toTex(tex_.header), r.Min, r.Max, ImVec2(0, 0), ImVec2(1, 1),
                            IM_COL32(255, 255, 255, 70), rad);
    }
    dl->AddRect(r.Min, r.Max, IM_COL32(255, 255, 255, 30), rad, 0, 1.0f);

    const float pad = 14.0f * s;
    const float d = 44.0f * s;
    const ImVec2 lc(r.Min.x + pad + d * 0.5f, r.GetCenter().y);
    const float pulse = 0.5f + 0.5f * std::sin(anim_ * 2.4f);
    dl->AddCircleFilled(lc, d * 0.5f + (4.0f + 2.0f * pulse) * s,
                        Accent(static_cast<int>(14.0f + 10.0f * pulse)), 48);
    dl->AddCircleFilled(lc, d * 0.5f, withA(gTheme.dark, 255), 48);
    if (tex_.logo) {
        dl->AddImageRounded(toTex(tex_.logo),
                            ImVec2(lc.x - d * 0.5f + 7.0f * s, lc.y - d * 0.5f + 7.0f * s),
                            ImVec2(lc.x + d * 0.5f - 7.0f * s, lc.y + d * 0.5f - 7.0f * s),
                            ImVec2(0, 0), ImVec2(1, 1), gTheme.accentBright,
                            (d - 14.0f * s) * 0.5f);
    } else {
        unsigned fb = 0;
        if (IconTextureFor(tex_, "icon_radar.png", &fb)) {
            const float fis = d * 0.62f;
            dl->AddImage(toTex(fb), ImVec2(lc.x - fis * 0.5f, lc.y - fis * 0.5f),
                         ImVec2(lc.x + fis * 0.5f, lc.y + fis * 0.5f),
                         ImVec2(0, 0), ImVec2(1, 1), gTheme.accentBright);
        } else {
            const float lfs = 15.0f * s;
            const ImVec2 lsz = textSizeMedium("LM", lfs);
            labelMedium(dl, ImVec2(lc.x - lsz.x * 0.5f, lc.y - lsz.y * 0.5f),
                        gTheme.accentBright, "LM", lfs);
        }
    }
    dl->AddCircle(lc, d * 0.5f, AccentBright(130), 48, 1.5f * s);

    const float tx = r.Min.x + pad + d + 12.0f * s;
    float titleSize = 22.0f * s;
    float subSize = 11.5f * s;
    const float lineGap = 3.0f * s;
    // Keep the two header lines clear of the LIVE pill/lock/hide cluster.
    const float textMaxW = std::max(40.0f, width - (pad + d + 12.0f * s) - 172.0f * s);
    ImVec2 ts = textSizeMedium(model_.title.c_str(), titleSize);
    if (ts.x > textMaxW) {
        titleSize *= textMaxW / ts.x;
        ts = textSizeMedium(model_.title.c_str(), titleSize);
    }
    ImVec2 ss = textSizeMedium(model_.subtitle.c_str(), subSize);
    if (ss.x > textMaxW) {
        subSize *= textMaxW / ss.x;
        ss = textSizeMedium(model_.subtitle.c_str(), subSize);
    }
    const float totalH = ts.y + lineGap + ss.y;
    const float ty = r.Min.y + (height - totalH) * 0.5f;
    labelMedium(dl, ImVec2(tx, ty), kColText, model_.title.c_str(), titleSize);
    labelMedium(dl, ImVec2(tx, ty + ts.y + lineGap), gTheme.accentTxt, model_.subtitle.c_str(), subSize);

    // Hide button (right)
    const float hideD = 34.0f * s;
    const ImVec2 hc(r.Max.x - pad - hideD * 0.5f, r.GetCenter().y);
    hideBtnCenter_ = hc;
    const Rect hideRect(ImVec2(hc.x - hideD * 0.5f, hc.y - hideD * 0.5f),
                        ImVec2(hc.x + hideD * 0.5f, hc.y + hideD * 0.5f));
    const ImGuiIO& io = ImGui::GetIO();
    // Generous hit target (44 px) around the visible 34 px icon.
    const float hideHit = std::max(44.0f * s, hideD + 10.0f * s);
    const Rect hideHitRect(ImVec2(hc.x - hideHit * 0.5f, hc.y - hideHit * 0.5f),
                           ImVec2(hc.x + hideHit * 0.5f, hc.y + hideHit * 0.5f));
    const bool hideHoverNow = io.MousePos.x >= hideHitRect.Min.x && io.MousePos.x <= hideHitRect.Max.x &&
                              io.MousePos.y >= hideHitRect.Min.y && io.MousePos.y <= hideHitRect.Max.y;
    hideHover_ = approach(hideHover_, hideHoverNow ? 1.0f : 0.0f, 16.0f * animRate_, dt);
    const float hs = 1.0f + 0.09f * hideHover_;
    dl->AddCircleFilled(hc, hideD * 0.5f * hs,
                        lerpColor(IM_COL32(255, 255, 255, 12), AccentBright(40), hideHover_), 48);
    dl->AddCircle(hc, hideD * 0.5f * hs,
                  lerpColor(IM_COL32(255, 255, 255, 44), AccentBright(190), hideHover_),
                  48, 1.5f * s);
    const ImU32 iconCol = lerpColor(gTheme.accentTxt, kColText, hideHover_);
    dl->AddLine(ImVec2(hc.x - 6.0f * s, hc.y), ImVec2(hc.x + 6.0f * s, hc.y), iconCol, 2.0f * s);

    // LIVE/OFFLINE pill left of the hide button, same bridgeOn_ as the footer.
    const bool online = bridgeOn_;
    const char* live = online ? "LIVE" : "OFFLINE";
    const float liveFs = 10.5f * s;
    const ImVec2 ls = textSizeMedium(live, liveFs);
    const float pillH = 26.0f * s;
    const float pillW = (9.0f + 6.0f + 5.0f) * s + ls.x + 10.0f * s;
    const Rect pill(ImVec2(hideRect.Min.x - 10.0f * s - pillW, r.Min.y + (height - pillH) * 0.5f),
                    ImVec2(hideRect.Min.x - 10.0f * s, r.Min.y + (height + pillH) * 0.5f));
    dl->AddRectFilled(pill.Min, pill.Max,
                      online ? Accent(16) : IM_COL32(255, 255, 255, 10), pillH * 0.5f);
    dl->AddRect(pill.Min, pill.Max,
                online ? AccentBright(70) : IM_COL32(180, 184, 192, 100), pillH * 0.5f, 0, 1.0f);
    const float pulse2 = 0.5f + 0.5f * std::sin(anim_ * 3.2f);
    const ImVec2 dot(pill.Min.x + 11.0f * s, pill.GetCenter().y);
    dl->AddCircleFilled(dot, 5.0f * s,
                        online ? Accent(static_cast<int>(20.0f + 26.0f * pulse2))
                               : IM_COL32(160, 164, 172, 26), 24);
    dl->AddCircleFilled(dot, 3.0f * s,
                        online ? AccentBright(255) : IM_COL32(180, 184, 192, 220), 24);
    labelMedium(dl, ImVec2(pill.Min.x + 19.0f * s, pill.GetCenter().y - ls.y * 0.5f),
                online ? kColText : kColDim, live, liveFs);

    // Lock button: toggles panel drag/resize so the panel can't be moved
    // by mistake mid-game.
    const float lockD = 34.0f * s;
    const float lockHit = std::max(44.0f * s, lockD + 10.0f * s);
    const ImVec2 lkc(pill.Min.x - 8.0f * s - lockD * 0.5f, r.GetCenter().y);
    const Rect lockHitRect(ImVec2(lkc.x - lockHit * 0.5f, lkc.y - lockHit * 0.5f),
                           ImVec2(lkc.x + lockHit * 0.5f, lkc.y + lockHit * 0.5f));
    const bool lockHoverNow = io.MousePos.x >= lockHitRect.Min.x && io.MousePos.x <= lockHitRect.Max.x &&
                              io.MousePos.y >= lockHitRect.Min.y && io.MousePos.y <= lockHitRect.Max.y;
    lockHover_ = approach(lockHover_, lockHoverNow ? 1.0f : 0.0f, 16.0f * animRate_, dt);
    {
        const float lk = locked_ ? 1.0f : 0.0f;
        const float lhov = lockHover_ * 0.35f + (locked_ ? 0.65f : 0.0f);
        dl->AddCircleFilled(lkc, lockD * 0.5f * (1.0f + 0.09f * lockHover_),
                            lerpColor(IM_COL32(255, 255, 255, 12),
                                      Accent(46), lhov), 48);
        dl->AddCircle(lkc, lockD * 0.5f * (1.0f + 0.09f * lockHover_),
                      lerpColor(IM_COL32(255, 255, 255, 44),
                                AccentBright(200), lhov), 48, 1.5f * s);
        const ImU32 lc = lerpColor(gTheme.accentTxt, gTheme.iceSoft, lhov);
        // Padlock: body + shackle (closed when locked, raised/open when not).
        const float bw = 11.0f * s, bh = 9.0f * s;
        const ImVec2 bMin(lkc.x - bw * 0.5f, lkc.y - 1.0f * s);
        const ImVec2 bMax(lkc.x + bw * 0.5f, bMin.y + bh);
        dl->AddRectFilled(bMin, bMax, lc, 2.5f * s);
        if (locked_) {
            dl->PathArcTo(ImVec2(lkc.x, bMin.y), 4.0f * s, kPi, 2.0f * kPi, 14);
            dl->PathStroke(lc, 0, 1.8f * s);
        } else {
            dl->PathArcTo(ImVec2(lkc.x + 3.0f * s, bMin.y - 1.5f * s), 3.6f * s,
                          kPi * 1.05f, kPi * 1.9f, 12);
            dl->PathStroke(lc, 0, 1.8f * s);
        }
        dl->AddCircleFilled(ImVec2(lkc.x, bMin.y + bh * 0.5f), 1.6f * s,
                            locked_ ? withA(gTheme.dark, 255) : withA(gTheme.dark, 220), 12);
        (void)lk;
    }
    ImGui::SetCursorScreenPos(lockHitRect.Min);
    if (ImGui::InvisibleButton("##lm_lock", ImVec2(lockHit, lockHit))) {
        locked_ = !locked_;
        state_.values["MENU::LOCK"] = locked_ ? 1 : 0;
        grabOffset_ = ImVec2(0.0f, 0.0f);
    }

    // Drag handle: header area left of the lock button (locked disables it)
    const float dragW = std::max(10.0f, lockHitRect.Min.x - 4.0f * s - r.Min.x);
    ImGui::SetCursorScreenPos(r.Min);
    ImGui::InvisibleButton("##lm_move", ImVec2(dragW, r.GetHeight()));
    if (!locked_) {
        if (ImGui::IsItemActivated()) {
            grabOffset_.x = io.MousePos.x - panelPos_.x;
            grabOffset_.y = io.MousePos.y - panelPos_.y;
        }
        if (ImGui::IsItemActive()) {
            panelPos_.x = io.MousePos.x - grabOffset_.x;
            panelPos_.y = io.MousePos.y - grabOffset_.y;
        }
    }

    // Hide triggers on release (like a normal button) so the finger is up
    // before the collapse starts and can't leak into the floating logo.
    ImGui::SetCursorScreenPos(hideHitRect.Min);
    if (ImGui::InvisibleButton("##lm_hide", ImVec2(hideHit, hideHit))) {
        hidden_ = true;
        hiddenArm_ = false;
        logoActive_ = false;
        logoDragArmed_ = false;
        const float ld = 46.0f * s;
        // Same geometry as drawHiddenWidget, so the collapse target is where
        // the floating logo will actually sit (clamped inside the display).
        char fpsBuf[32];
        if (realFps_ > 0.5f) std::snprintf(fpsBuf, sizeof(fpsBuf), "%.0f FPS", realFps_);
        else std::snprintf(fpsBuf, sizeof(fpsBuf), "FPS --");
        const ImVec2 fs = textSize(fpsBuf, 10.5f * s);
        const float logoW = ld + 8.0f * s + (9.0f + 6.0f + 5.0f) * s + fs.x + 9.0f * s;
        hiddenPos_.x = clampf(hc.x - ld * 0.5f, 0.0f, std::max(0.0f, io.DisplaySize.x - logoW));
        hiddenPos_.y = clampf(hc.y - ld * 0.5f, 0.0f, std::max(0.0f, io.DisplaySize.y - ld));
        hiddenPosInit_ = true;
        scrollDragging_ = false;
        sliderActive_ = false;
        pressStart_ = ImVec2(-1.0f, -1.0f);
        grabOffset_ = ImVec2(0.0f, 0.0f);
    }
}

void Ui::drawTabs(ImDrawList* dl, const ImVec2& pos, float width, float height, float dt) {
    const float s = effScale();
    const int n = static_cast<int>(model_.tabs.size());
    if (n == 0) return;

    // Vertical icon rail in the RYZO style: circular active tab, icon inside,
    // short label underneath, thin accent separator on the right.
    dl->AddLine(ImVec2(pos.x + width - 0.5f * s, pos.y + 2.0f * s),
                ImVec2(pos.x + width - 0.5f * s, pos.y + height - 2.0f * s),
                withA(gTheme.accent, 30), 1.0f);

    const float padY = 4.0f * s;
    const float cellH = std::min(98.0f * s, (height - padY * 2.0f) / static_cast<float>(n));
    const float totalH = cellH * static_cast<float>(n);
    const float top = pos.y + std::max(0.0f, (height - totalH) * 0.5f);
    const float circleD = 50.0f * s;
    const float iconSize = 25.0f * s;
    const float labelFs = 10.5f * s;

    for (int i = 0; i < n; ++i) {
        const Tab& tab = model_.tabs[i];
        const Rect cell(ImVec2(pos.x, top + static_cast<float>(i) * cellH),
                        ImVec2(pos.x + width - 5.0f * s, top + static_cast<float>(i + 1) * cellH));
        ImGui::PushID(200 + i);
        ImGui::SetCursorScreenPos(cell.Min);
        ImGui::InvisibleButton("##tab", ImVec2(cell.GetWidth(), cell.GetHeight()));
        const bool hovered = ImGui::IsItemHovered();
        const bool clicked = ImGui::IsItemClicked();
        ImGui::PopID();
        if (clicked && activeTab_ != i) {
            activeTab_ = i;
            hexOpen_ = false;
            scrollTarget_ = 0.0f;
            scroll_ = 0.0f;
            pressStart_ = ImVec2(-1.0f, -1.0f);
            scrollDragging_ = false;
        }
        const bool selTarget = (i == activeTab_);
        float& sel = tabAnim_[i];
        approach(sel, selTarget ? 1.0f : 0.0f, 16.0f * animRate_, dt);
        float& hov = tabHover_[i];
        approach(hov, hovered ? 1.0f : 0.0f, 16.0f * animRate_, dt);

        const ImVec2 ts = textSizeMedium(tab.name.c_str(), labelFs);
        const float contentH = circleD + 4.0f * s + ts.y;
        const float startY = cell.Min.y + std::max(0.0f, (cell.GetHeight() - contentH) * 0.5f);
        const ImVec2 center(cell.GetCenter().x, startY + circleD * 0.5f);

        if (sel > 0.01f) {
            dl->AddCircleFilled(center, circleD * 0.5f + 5.0f * s, Accent(static_cast<int>(26.0f * sel)), 36);
        }
        const ImU32 fill = lerpColor(gTheme.segBg, gTheme.accent, sel);
        dl->AddCircleFilled(center, circleD * 0.5f, fill, 40);
        dl->AddCircle(center, circleD * 0.5f,
                      lerpColor(withA(gTheme.accent, 70), gTheme.accentBright, std::max(sel, hov * 0.6f)),
                      40, 1.4f * s);

        unsigned iconTex = 0;
        if (IconTextureFor(tex_, tab.icon.c_str(), &iconTex)) {
            const ImU32 tint = lerpColor(lerpColor(gTheme.accentTxt, gTheme.accentBright, hov), withA(gTheme.dark, 255), sel);
            dl->AddImage(toTex(iconTex),
                         ImVec2(center.x - iconSize * 0.5f, center.y - iconSize * 0.5f),
                         ImVec2(center.x + iconSize * 0.5f, center.y + iconSize * 0.5f),
                         ImVec2(0, 0), ImVec2(1, 1), tint);
        } else {
            const ImVec2 ns = textSizeMedium(tab.name.c_str(), 12.0f * s);
            labelMedium(dl, ImVec2(center.x - ns.x * 0.5f, center.y - ns.y * 0.5f),
                        lerpColor(gTheme.accentTxt, withA(gTheme.dark, 255), sel),
                        tab.name.substr(0, 2).c_str(), 12.0f * s);
        }
        const ImU32 labelCol = lerpColor(lerpColor(gTheme.accentTxt, gTheme.accentBright, hov),
                                         kColText, sel);
        labelMedium(dl, ImVec2(cell.GetCenter().x - ts.x * 0.5f, startY + circleD + 4.0f * s),
                    labelCol, tab.name.c_str(), labelFs);
    }
}

void Ui::drawItems(ImDrawList* dl, const ImVec2& pos, float width, const Tab& tab,
                   float scroll, float viewTop, float viewBottom, float dt) {
    const float s = effScale();
    const float gap = 10.0f * s;
    const float padX = 16.0f * s;
    const float headerH = 32.0f * s;
    const float labelFs = 15.5f * s;
    const float valueFs = 14.0f * s;
    float cy = pos.y - scroll;

    const bool simpleMode = simpleModeOn(state_);
    for (size_t idx = 0; idx < tab.items.size(); ++idx) {
        const MenuItem& it = tab.items[idx];
        if (it.advanced && simpleMode) continue;
        if (it.type == ItemType::Header) {
            const float top = cy, bottom = cy + headerH;
            if (bottom > viewTop && top < viewBottom) {
                const float hs = 11.0f * s;
                const ImVec2 ts = textSizeMedium(it.label.c_str(), hs);
                const float midY = cy + headerH * 0.5f;
                unsigned hTex = 0;
                const bool hasHIcon = IconTextureFor(tex_, it.icon.c_str(), &hTex);
                const float hIconSize = 15.0f * s;
                float hx = pos.x + 12.0f * s;
                if (hasHIcon) {
                    hx = pos.x + 2.0f * s;
                    const float pillH = 25.0f * s;
                    const float pillW = hIconSize + 6.0f * s + ts.x + 16.0f * s;
                    const Rect pill(ImVec2(hx, midY - pillH * 0.5f),
                                    ImVec2(hx + pillW, midY + pillH * 0.5f));
                    dl->AddRectFilled(pill.Min, pill.Max, gTheme.accent, 7.0f * s);
                    dl->AddRect(pill.Min, pill.Max, withA(gTheme.accentBright, 180), 7.0f * s, 0, 1.0f);
                    dl->AddImage(toTex(hTex),
                                 ImVec2(hx + 7.0f * s, midY - hIconSize * 0.5f),
                                 ImVec2(hx + 7.0f * s + hIconSize, midY + hIconSize * 0.5f),
                                 ImVec2(0, 0), ImVec2(1, 1), withA(gTheme.dark, 255));
                    labelMedium(dl, ImVec2(hx + 7.0f * s + hIconSize + 6.0f * s, midY - ts.y * 0.5f),
                                withA(gTheme.dark, 255), it.label.c_str(), hs);
                    hx = pill.Max.x + 8.0f * s;
                } else {
                    dl->AddRectFilled(ImVec2(pos.x + 2.0f * s, midY - 7.0f * s),
                                      ImVec2(pos.x + 5.0f * s, midY + 7.0f * s),
                                      Accent(220), 1.5f * s);
                    labelMedium(dl, ImVec2(hx, midY - ts.y * 0.5f), gTheme.accentTxt,
                                it.label.c_str(), hs);
                    hx += ts.x + 8.0f * s;
                }
                if (hx < pos.x + width - 4.0f * s) {
                    dl->AddLine(ImVec2(hx, midY), ImVec2(pos.x + width, midY), kColHairline, 1.0f);
                }
            }
            cy += headerH + gap;
            continue;
        }

        const float cardH = itemHeight(it, s);
        const float top = cy, bottom = cy + cardH;
        const bool visible = bottom > viewTop && top < viewBottom;
        if (visible) {
            ImGui::PushID(static_cast<int>(idx));
            const bool accentLocked = (it.key == "MENU::ACCENT_R" || it.key == "MENU::ACCENT_G" ||
                                       it.key == "MENU::ACCENT_B") &&
                                      state_.values["MENU::ACCENT_CUSTOM"] == 0;
            const int itemVtx = dl->VtxBuffer.Size;
            ImGui::BeginDisabled(accentLocked);
            const Rect card(ImVec2(pos.x, top), ImVec2(pos.x + width, bottom));
            const bool hovered = ImGui::IsMouseHoveringRect(card.Min, card.Max);
            const int animKey = activeTab_ * 1000 + static_cast<int>(idx);
            float& hov = cardAnim_[animKey];
            approach(hov, hovered ? 1.0f : 0.0f, 14.0f * animRate_, dt);

            const float rad = 10.0f * s;
            dl->AddRectFilled(card.Min, card.Max, lerpColor(gTheme.card, gTheme.cardHover, hov), rad);
            if (hov > 0.01f) {
                const int ha = static_cast<int>(34.0f * hov);
                dl->AddRectFilledMultiColor(ImVec2(card.Min.x + rad * 0.6f, card.Min.y + 1.0f),
                                            ImVec2(card.Max.x - rad * 0.6f, card.Min.y + cardH * 0.75f),
                                            AccentDim(ha), AccentDim(ha),
                                            AccentDim(0), AccentDim(0));
            }
            dl->AddRect(card.Min, card.Max,
                        lerpColor(IM_COL32(255, 255, 255, 22), AccentBright(110), hov),
                        rad, 0, 1.0f);

            const std::string cIconName = cardIconName(it.key);
            unsigned cTex = 0;
            const bool isToggle = (it.type == ItemType::Toggle);
            const bool hasCIcon = !isToggle && IconTextureFor(tex_, cIconName.c_str(), &cTex);
            const float iconW = 18.0f * s;
            const float iconLead = hasCIcon ? iconW + 8.0f * s : 0.0f;
            if (hasCIcon) {
                float iconY = top + 10.0f * s;
                if (it.type == ItemType::Toggle) iconY = top + (cardH - iconW) * 0.5f;
                if (it.type == ItemType::Button) iconY = top + (cardH - iconW) * 0.5f;
                dl->AddImage(toTex(cTex),
                             ImVec2(pos.x + padX, iconY),
                             ImVec2(pos.x + padX + iconW, iconY + iconW),
                             ImVec2(0, 0), ImVec2(1, 1),
                             IceSoft(215));
            }

            if (it.type == ItemType::ColorPicker) {
                const int cr = clampi(state_.values["MENU::ACCENT_R"], 0, 255);
                const int cg = clampi(state_.values["MENU::ACCENT_G"], 0, 255);
                const int cb = clampi(state_.values["MENU::ACCENT_B"], 0, 255);
                const float sw = 40.0f * s;
                const Rect swatch(ImVec2(pos.x + padX, top + (cardH - sw) * 0.5f),
                                  ImVec2(pos.x + padX + sw, top + (cardH + sw) * 0.5f));
                dl->AddRectFilled(swatch.Min, swatch.Max, IM_COL32(cr, cg, cb, 255), 9.0f * s);
                dl->AddRect(swatch.Min, swatch.Max, IM_COL32(255, 255, 255, 80), 9.0f * s, 0, 1.2f * s);
                const float hx = swatch.Max.x + 12.0f * s;
                const Rect field(ImVec2(hx, top + 18.0f * s),
                                 ImVec2(card.Max.x - padX, bottom - 18.0f * s));
                dl->AddRectFilled(field.Min, field.Max, withA(gTheme.dark, 170), 8.0f * s);
                dl->AddRect(field.Min, field.Max, AccentBright(120), 8.0f * s, 0, 1.0f);
                char hbuf[16];
                std::snprintf(hbuf, sizeof(hbuf), "#%02X%02X%02X", cr, cg, cb);
                const float hfs = 14.0f * s;
                const ImVec2 hts = textSizeMedium(hbuf, hfs);
                labelMedium(dl, ImVec2(field.Min.x + 10.0f * s, field.GetCenter().y - hts.y * 0.5f),
                            kColText, hbuf, hfs);
                {
                    const ImVec2 hs = textSize("EDIT", 10.0f * s);
                    label(dl, ImVec2(field.Max.x - hs.x - 10.0f * s, field.GetCenter().y - hs.y * 0.5f),
                          gTheme.accentTxt, "EDIT", 10.0f * s);
                }
                ImGui::SetCursorScreenPos(field.Min);
                ImGui::InvisibleButton("##hex", ImVec2(field.GetWidth(), field.GetHeight()));
                if (ImGui::IsItemClicked()) {
                    std::snprintf(hexEdit_, sizeof(hexEdit_), "%02X%02X%02X", cr, cg, cb);
                    hexOpen_ = true;
                }
                ImGui::EndDisabled();
                ImGui::PopID();
                cy += cardH + gap;
                continue;
            }

            if (it.type == ItemType::Button) {
                const Rect br(ImVec2(pos.x + padX + iconLead, top + 11.0f * s),
                              ImVec2(pos.x + width - padX, bottom - 11.0f * s));
                ImGui::SetCursorScreenPos(br.Min);
                ImGui::InvisibleButton("##btn", ImVec2(br.GetWidth(), br.GetHeight()));
                const bool bHover = ImGui::IsItemHovered();
                const bool bClick = ImGui::IsItemClicked();
                float& bHov = buttonHover_[it.key];
                approach(bHov, bHover ? 1.0f : 0.0f, 18.0f * animRate_, dt);
                float& bPress = buttonPress_[it.key];
                if (bClick) bPress = 1.0f;
                bPress = approach(bPress, 0.0f, 9.0f * animRate_, dt);
                const float press = clampf(bPress, 0.0f, 1.0f);
                const Rect bDraw(ImVec2(br.Min.x, br.Min.y + 1.2f * s * press),
                                 ImVec2(br.Max.x, br.Max.y + 1.2f * s * press));
                dl->AddRectFilled(bDraw.Min, bDraw.Max,
                                  lerpColor(gTheme.accent, gTheme.accentBright, bHov * 0.65f),
                                  9.0f * s);
                dl->AddRect(bDraw.Min, bDraw.Max,
                            withA(gTheme.accentBright, static_cast<int>(150.0f + 80.0f * bHov)),
                            9.0f * s, 0, 1.0f);
                const float bfs = 13.5f * s;
                const ImVec2 bs = textSizeMedium(it.label.c_str(), bfs);
                labelMedium(dl, ImVec2(bDraw.GetCenter().x - bs.x * 0.5f,
                                       bDraw.GetCenter().y - bs.y * 0.5f),
                            withA(gTheme.dark, 255), it.label.c_str(), bfs);
                if (bClick) {
                    if (it.key == "MENU::RESET") resetAllSettings();
                    else if (it.key == "MENU::SAVE_PRESET") savePreset();
                    else if (it.key == "MENU::LOAD_PRESET") loadPreset();
                }
                if (accentLocked) fadeVtx(dl, itemVtx, 0.38f);
                ImGui::EndDisabled();
                ImGui::PopID();
                cy += cardH + gap;
                continue;
            }

            int& val = state_.values[it.key];
            if (it.type == ItemType::Toggle) {
                float& anim = toggleAnim_[it.key];
                approach(anim, val ? 1.0f : 0.0f, 18.0f * animRate_, dt);
                const float cbSize = 24.0f * s;
                const Rect cb(ImVec2(pos.x + padX, card.Min.y + (cardH - cbSize) * 0.5f),
                              ImVec2(pos.x + padX + cbSize, card.Min.y + (cardH + cbSize) * 0.5f));
                const bool hasDesc = !it.description.empty();
                const ImVec2 ls = textSizeMedium(it.label.c_str(), labelFs);
                const float labelY = hasDesc ? card.Min.y + 10.0f * s
                                             : card.Min.y + (cardH - ls.y) * 0.5f;
                labelMedium(dl, ImVec2(pos.x + padX + cbSize + 11.0f * s, labelY),
                            kColText, it.label.c_str(), labelFs);
                if (hasDesc) {
                    const float dfs = 10.5f * s;
                    label(dl, ImVec2(pos.x + padX + cbSize + 11.0f * s, card.Min.y + 32.0f * s),
                          kColDim, it.description.c_str(), dfs);
                }
                if (toggleWidget("t", cb, anim)) {
                    val = val ? 0 : 1;
                    sink_.onToggle(it.key, val != 0);
                }
            } else if (it.type == ItemType::Seekbar) {
                const ImVec2 ls = textSizeMedium(it.label.c_str(), labelFs);
                const float labelY = card.Min.y + 11.0f * s;
                labelMedium(dl, ImVec2(pos.x + padX + iconLead, labelY), kColText, it.label.c_str(), labelFs);
                char buf[24];
                std::snprintf(buf, sizeof(buf), "%d", val);
                const ImVec2 vs = textSizeMedium(buf, valueFs);
                const float chipH = 24.0f * s;
                const float chipW = vs.x + 18.0f * s;
                const Rect chip(ImVec2(card.Max.x - padX - chipW, labelY + (ls.y - chipH) * 0.5f),
                                ImVec2(card.Max.x - padX, labelY + (ls.y + chipH) * 0.5f));
                dl->AddRectFilled(chip.Min, chip.Max, IM_COL32(255, 255, 255, 12), chipH * 0.5f);
                dl->AddRect(chip.Min, chip.Max, AccentBright(60), chipH * 0.5f, 0, 1.0f);
                labelMedium(dl, ImVec2(chip.Min.x + 9.0f * s, chip.GetCenter().y - vs.y * 0.5f),
                            gTheme.iceSoft, buf, valueFs);
                const Rect sr(ImVec2(pos.x + padX, card.Min.y + 38.0f * s),
                              ImVec2(card.Max.x - padX, card.Max.y - 8.0f * s));
                if (sliderWidget("s", it.key.c_str(), sr, it.minValue, it.maxValue, val, dt)) {
                    sink_.onSlider(it.key, val);
                }
            } else if (it.type == ItemType::Radio) {
                labelMedium(dl, ImVec2(pos.x + padX + iconLead, card.Min.y + 9.0f * s), kColText, it.label.c_str(), labelFs);
                const Rect rr(ImVec2(pos.x + padX, card.Min.y + 33.0f * s),
                              ImVec2(card.Max.x - padX, card.Max.y - 9.0f * s));
                bool changed = false;
                const int nv = radioWidget("r", it.key.c_str(), rr, it.options, val, changed, dt);
                if (changed) {
                    val = nv;
                    sink_.onRadio(it.key, val);
                }
            }
            if (accentLocked) fadeVtx(dl, itemVtx, 0.38f);
            ImGui::EndDisabled();
            ImGui::PopID();
        }
        cy += cardH + gap;
    }
}

void Ui::drawFooter(ImDrawList* dl, const ImVec2& pos, float width, float height) {
    const float s = effScale();
    dl->AddLine(ImVec2(pos.x, pos.y + 1.0f), ImVec2(pos.x + width, pos.y + 1.0f),
                withA(gTheme.accent, 26), 1.0f);
    const float midY = pos.y + 1.0f + (height - 1.0f) * 0.5f;
    const float pulse = 0.5f + 0.5f * std::sin(anim_ * 3.0f);

    // Right side: LINK / MOD status with pulsing indicator dots.
    const float sfs = 9.5f * s;
    char linkTxt[24], modTxt[24];
    std::snprintf(linkTxt, sizeof(linkTxt), "LINK %s", bridgeOn_ ? "ON" : "OFF");
    std::snprintf(modTxt, sizeof(modTxt), "MOD %s", moduleOn_ ? "ON" : "OFF");
    const ImVec2 lw = textSizeMedium(linkTxt, sfs);
    const ImVec2 mw = textSizeMedium(modTxt, sfs);
    float cursorR = pos.x + width - 2.0f * s;
    const float dotR = 2.6f * s;
    const float dotGap = 6.0f * s;
    const float statusGap = 10.0f * s;

    auto drawStatus = [&](const char* label, const ImVec2& tw, bool on, float rightEdge) {
        const float tx = rightEdge - tw.x;
        const ImVec2 c(tx - dotGap - dotR, midY);
        const ImU32 col = on ? AccentBright(235) : kColFaint;
        if (on) dl->AddCircleFilled(c, dotR + 2.2f * s * pulse, Accent(static_cast<int>(15.0f + 20.0f * pulse)), 20);
        dl->AddCircleFilled(c, dotR, col, 16);
        labelMedium(dl, ImVec2(tx, midY - tw.y * 0.5f), on ? gTheme.accentTxt : kColFaint, label, sfs);
    };
    drawStatus(modTxt, mw, moduleOn_, cursorR);
    cursorR -= mw.x + dotGap + dotR + statusGap;
    drawStatus(linkTxt, lw, bridgeOn_, cursorR);
    const float leftLimit = cursorR - lw.x - dotGap - dotR - 8.0f * s;

    // Left: pulsing status dot + FPS readout + sparkline. Both the HUD and
    // this readout use the same realFps_ value (-- when bridge has no sample).
    const bool haveFps = realFps_ > 0.5f;
    char buf[64];
    if (haveFps) std::snprintf(buf, sizeof(buf), "%.0f FPS", realFps_);
    else std::snprintf(buf, sizeof(buf), "FPS --");
    const float fs = 10.5f * s;
    const ImVec2 ts = textSizeMedium(buf, fs);
    float x = pos.x + 3.0f * s;
    const ImVec2 dotPos(x + 3.0f * s, midY);
    dl->AddCircleFilled(dotPos, 5.0f * s * (0.75f + 0.25f * pulse), Accent(static_cast<int>(16.0f + 18.0f * pulse)), 20);
    dl->AddCircleFilled(dotPos, 2.6f * s, bridgeOn_ ? gTheme.accentBright : kColFaint, 16);
    x += 11.0f * s;
    labelMedium(dl, ImVec2(x, midY - ts.y * 0.5f), kColText, buf, fs);
    x += ts.x + 10.0f * s;

    const float gW = std::min(110.0f * s, leftLimit - x);
    const float gH = height * 0.62f;
    if (haveFps && gW > 22.0f * s && fpsCount_ > 1) {
        const float top = midY - gH * 0.5f;
        const float bot = midY + gH * 0.5f;
        dl->AddLine(ImVec2(x, bot), ImVec2(x + gW, bot), IM_COL32(255, 255, 255, 14), 1.0f);
        float peak = 60.0f;
        for (int i = 0; i < fpsCount_; ++i) {
            const int idx = (fpsHead_ - fpsCount_ + i + kFpsHist * 2) % kFpsHist;
            peak = std::max(peak, fpsHist_[idx]);
        }
        const float stepX = gW / static_cast<float>(kFpsHist - 1);
        ImVec2 prev(0.0f, 0.0f);
        for (int i = 0; i < fpsCount_; ++i) {
            const int idx = (fpsHead_ - fpsCount_ + i + kFpsHist * 2) % kFpsHist;
            const float t = clampf(fpsHist_[idx] / peak, 0.0f, 1.0f);
            const ImVec2 p(x + gW - static_cast<float>(fpsCount_ - 1 - i) * stepX,
                           bot - t * (bot - top));
            if (i > 0) dl->AddLine(prev, p, AccentBright(150), 1.4f * s);
            prev = p;
        }
        dl->AddCircleFilled(prev, 2.0f * s, AccentBright(235), 12);
    }
}

void Ui::drawResizeGrip(ImDrawList* dl, const ImVec2& corner, bool enabled) {
    const float s = effScale();
    const ImU32 col = enabled ? AccentBright(170) : AccentBright(52);
    for (int i = 0; i < 3; ++i) {
        const float off = (10.0f + static_cast<float>(i) * 7.0f) * s;
        dl->AddLine(ImVec2(corner.x - off, corner.y - 8.0f * s),
                    ImVec2(corner.x - 8.0f * s, corner.y - off),
                    col, 2.0f * s);
    }
}

void Ui::drawHiddenWidget(float dt) {
    const float s = effScale();
    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;
    const float d = 46.0f * s;
    const float gap = 8.0f * s;
    char fpsBuf[32];
    if (realFps_ > 0.5f) std::snprintf(fpsBuf, sizeof(fpsBuf), "%.0f FPS", realFps_);
    else std::snprintf(fpsBuf, sizeof(fpsBuf), "FPS --");
    const float fs = 10.5f * s;
    const ImVec2 ts = textSize(fpsBuf, fs);
    const float pillW = (9.0f + 6.0f + 5.0f) * s + ts.x + 9.0f * s;
    const float pillH = 26.0f * s;
    const float totalW = d + gap + pillW;
    const float totalH = d;

    if (!hiddenPosInit_) {
        hiddenPos_ = ImVec2(14.0f * s, 96.0f * s);
        hiddenPosInit_ = true;
    }
    hiddenPos_.x = clampf(hiddenPos_.x, 0.0f, std::max(0.0f, W - totalW));
    hiddenPos_.y = clampf(hiddenPos_.y, 0.0f, std::max(0.0f, H - totalH));

    // After a drag, glide the logo to the nearest screen edge.
    if (logoSnap_ && !logoActive_) {
        approach(hiddenPos_.x, logoSnapX_, 16.0f, dt);
        if (std::fabs(hiddenPos_.x - logoSnapX_) < 0.25f) {
            hiddenPos_.x = logoSnapX_;
            logoSnap_ = false;
        }
    }

    const float lProg = smooth01(0.45f, 1.0f, hiddenAnim_);
    const float logoScale = lerpf(0.45f, 1.0f, easeOutCubic(lProg));
    const float logoAlpha = lProg;

    ImGui::SetNextWindowPos(hiddenPos_);
    ImGui::SetNextWindowSize(ImVec2(totalW, totalH));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
    ImGui::Begin("##lm_hidden", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const int vtxStart = dl->VtxBuffer.Size;
    const ImVec2 c(hiddenPos_.x + d * 0.5f, hiddenPos_.y + d * 0.5f);
    const float r = d * 0.5f;
    const float pulse = 0.5f + 0.5f * std::sin(anim_ * 2.6f);
    dl->AddCircleFilled(c, r + (7.0f + 3.0f * pulse) * s,
                        Accent(static_cast<int>(16.0f + 12.0f * pulse)), 56);
    dl->AddCircleFilled(c, r + 2.0f * s, IM_COL32(0, 0, 0, 90), 56);
    dl->AddCircleFilled(c, r, withA(gTheme.dark, 246), 56);
    if (tex_.logo) {
        dl->AddImageRounded(toTex(tex_.logo),
                            ImVec2(c.x - r + 3.0f * s, c.y - r + 3.0f * s),
                            ImVec2(c.x + r - 3.0f * s, c.y + r - 3.0f * s),
                            ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 255), r - 3.0f * s);
    } else {
        const ImVec2 lsz = textSize("LM", 16.0f * s);
        label(dl, ImVec2(c.x - lsz.x * 0.5f, c.y - lsz.y * 0.5f), kColText, "LM", 16.0f * s);
    }
    dl->AddCircle(c, r, AccentBright(150), 56, 1.5f * s);

    const Rect pill(ImVec2(hiddenPos_.x + d + gap, hiddenPos_.y + (totalH - pillH) * 0.5f),
                    ImVec2(hiddenPos_.x + d + gap + pillW, hiddenPos_.y + (totalH + pillH) * 0.5f));
    dl->AddRectFilled(pill.Min, pill.Max, withA(gTheme.dark, 235), pillH * 0.5f);
    dl->AddRect(pill.Min, pill.Max, AccentBright(55), pillH * 0.5f, 0, 1.0f);
    const ImVec2 dot(pill.Min.x + 11.0f * s, pill.GetCenter().y);
    dl->AddCircleFilled(dot, 5.2f * s,
                        Accent(static_cast<int>(26.0f + 18.0f * pulse)), 24);
    dl->AddCircleFilled(dot, 3.0f * s, AccentBright(255), 24);
    label(dl, ImVec2(pill.Min.x + 19.0f * s, pill.GetCenter().y - ts.y * 0.5f), kColText, fpsBuf, fs);

    const bool interactive = hidden_ && hiddenAnim_ >= 0.999f;
    if (interactive) {
        ImGui::SetCursorScreenPos(hiddenPos_);
        ImGui::InvisibleButton("##lm_logo", ImVec2(totalW, totalH));
        if (!hiddenArm_) {
            // The finger that pressed Hide must be lifted before the logo
            // accepts a tap; otherwise a long press would instantly reopen.
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) hiddenArm_ = true;
            logoActive_ = false;
            logoDragArmed_ = false;
        } else {
            if (ImGui::IsItemActivated()) {
                logoActive_ = true;
                logoDragArmed_ = false;
                logoSnap_ = false;
                logoPressPos_ = io.MousePos;
                logoGrabOffset_.x = io.MousePos.x - hiddenPos_.x;
                logoGrabOffset_.y = io.MousePos.y - hiddenPos_.y;
            }
            if (logoActive_ && ImGui::IsItemActive()) {
                const float dx = io.MousePos.x - logoPressPos_.x;
                const float dy = io.MousePos.y - logoPressPos_.y;
                // Dead zone so a normal tap with a little finger slide doesn't
                // count as a drag (screen touch slop is ~25 px).
                const float dragSlop = 24.0f * s;
                if (!logoDragArmed_ && dx * dx + dy * dy > dragSlop * dragSlop) {
                    logoDragArmed_ = true;
                }
                if (logoDragArmed_) {
                    hiddenPos_.x = clampf(io.MousePos.x - logoGrabOffset_.x, 0.0f,
                                          std::max(0.0f, W - totalW));
                    hiddenPos_.y = clampf(io.MousePos.y - logoGrabOffset_.y, 0.0f,
                                          std::max(0.0f, H - totalH));
                }
            }
            if (ImGui::IsItemDeactivated()) {
                if (logoActive_ && !logoDragArmed_) {
                    hidden_ = false;
                    hiddenArm_ = false;
                    logoDragArmed_ = false;
                    logoSnap_ = false;
                    scrollDragging_ = false;
                    sliderActive_ = false;
                    pressStart_ = ImVec2(-1.0f, -1.0f);
                    flingVel_ = 0.0f;
                } else if (logoActive_ && logoDragArmed_) {
                    logoSnapX_ = (hiddenPos_.x + totalW * 0.5f < W * 0.5f)
                                     ? 0.0f
                                     : std::max(0.0f, W - totalW);
                    logoSnap_ = true;
                }
                logoActive_ = false;
                logoDragArmed_ = false;
            }
        }
    } else {
        logoActive_ = false;
        logoDragArmed_ = false;
    }
    (void)dt;
    applyVtxTransform(dl, vtxStart, c, logoScale, logoAlpha, ImVec2(0, 0));
    ImGui::End();
}

void Ui::draw(float dt) {
    dt = clampf(dt, 0.0f, 0.1f);
    anim_ += dt;
    fps_ = dt > 0.0001f ? fps_ * 0.9f + (1.0f / dt) * 0.1f : fps_;
    // Prefer the game's own frame counter over the overlay loop's dt; dt only
    // says how fast ImGui rendered, not how fast the game did.
    if (realFps_ > 0.5f) fps_ = realFps_;
    if (toastT_ > 0.0f) toastT_ = std::max(0.0f, toastT_ - dt);
    {
        auto sval = [this](const char* k, int def) {
            auto it = state_.values.find(k);
            return it == state_.values.end() ? def : it->second;
        };
        const float targetUi = clampf(static_cast<float>(sval("MENU::SCALE", 100)) / 100.0f, 0.7f, 1.3f);
        uiScale_ = approach(uiScale_, targetUi, 14.0f * animRate_, dt);
        const float targetAlpha = clampf(static_cast<float>(sval("MENU::ALPHA", 92)) / 100.0f, 0.4f, 1.0f);
        panelOpacity_ = approach(panelOpacity_, targetAlpha, 14.0f * animRate_, dt);
        locked_ = sval("MENU::LOCK", 0) != 0;
        animQuality_ = clampi(sval("MENU::ANIM_QUALITY", 2), 0, 2);
        bgQuality_ = clampi(sval("MENU::BG_QUALITY", 3), 0, 3);
        animRate_ = animQuality_ == 0 ? 2.6f : (animQuality_ == 1 ? 1.0f : 0.78f);
        const int theme = clampi(sval("MENU::THEME", 0), 0, kThemeCount - 1);
        const ThemePalette& baseTheme = kThemes[theme];
        const int tr = static_cast<int>(baseTheme.accent & 0xffu);
        const int tg = static_cast<int>((baseTheme.accent >> 8) & 0xffu);
        const int tb = static_cast<int>((baseTheme.accent >> 16) & 0xffu);
        auto setAccentSliders = [&](int r, int g, int b) {
            state_.values["MENU::ACCENT_R"] = r;
            state_.values["MENU::ACCENT_G"] = g;
            state_.values["MENU::ACCENT_B"] = b;
        };
        bool custom = sval("MENU::ACCENT_CUSTOM", 0) != 0;
        if (themeIdx_ < 0) {
            themeIdx_ = theme;
            if (!custom) setAccentSliders(tr, tg, tb);
        } else if (theme != themeIdx_) {
            // Selecting a theme must always be visible: drop the Custom Accent
            // override and point the RGB sliders at the new theme accent.
            if (custom) {
                state_.values["MENU::ACCENT_CUSTOM"] = 0;
                sink_.onToggle("MENU::ACCENT_CUSTOM", false);
                custom = false;
            }
            setAccentSliders(tr, tg, tb);
            themeIdx_ = theme;
            setToast((std::string("Theme applied: ") + kThemeNames[theme]).c_str());
        }
        if (!custom && lastAccentCustom_ == 1) setAccentSliders(tr, tg, tb);
        lastAccentCustom_ = custom ? 1 : 0;

        ThemePalette palette = baseTheme;
        if (custom) {
            const int ar = clampi(sval("MENU::ACCENT_R", tr), 0, 255);
            const int ag = clampi(sval("MENU::ACCENT_G", tg), 0, 255);
            const int ab = clampi(sval("MENU::ACCENT_B", tb), 0, 255);
            palette.accent = IM_COL32(ar, ag, ab, 255);
            palette.accentBright = mixWhiteRgb(ar, ag, ab, 0.42f);
            palette.accentDim = scaleRgb(ar, ag, ab, 0.72f);
            palette.accentTxt = mixWhiteRgb(ar, ag, ab, 0.32f);
            palette.iceSoft = mixWhiteRgb(ar, ag, ab, 0.80f);
            palette.glow = scaleRgb(ar, ag, ab, 0.36f);
        }
        gTheme = palette;
        bgAnim_ = sval("MENU::BG_ANIM", 1) != 0 && bgQuality_ > 0;
        bgSpeed_ = clampf(static_cast<float>(sval("MENU::BG_SPEED", 55)) / 100.0f, 0.0f, 1.0f);
    }
    fpsHistTimer_ += dt;
    if (fpsHistTimer_ >= 0.12f) {
        fpsHistTimer_ = 0.0f;
        fpsHist_[fpsHead_] = fps_;
        fpsHead_ = (fpsHead_ + 1) % kFpsHist;
        if (fpsCount_ < kFpsHist) ++fpsCount_;
    }
    if (!visible_) {
        touchValid_ = false;
        return;
    }

    ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;
    if (W < 32.0f || H < 32.0f) return;

    const float s = effScale();

    appear_ = std::min(1.0f, appear_ + dt * 4.5f);
    {
        const float dir = hidden_ ? 1.0f : -1.0f;
        const float dur = hidden_ ? kHideDur : kShowDur;
        hiddenAnim_ = clampf(hiddenAnim_ + dir * dt / dur, 0.0f, 1.0f);
    }

    const float panelPresence = 1.0f - hiddenAnim_;
    const float logoPresence = hiddenAnim_;
    const bool panelInteractive = !hidden_ && hiddenAnim_ <= 0.0005f && !hexOpen_;

    float ux1 = 1e9f, uy1 = 1e9f, ux2 = -1e9f, uy2 = -1e9f;
    bool anyTouch = false;
    auto addTouch = [&](float x1, float y1, float x2, float y2) {
        if (x2 <= x1 || y2 <= y1) return;
        ux1 = std::min(ux1, x1); uy1 = std::min(uy1, y1);
        ux2 = std::max(ux2, x2); uy2 = std::max(uy2, y2);
        anyTouch = true;
    };

    if (panelPresence > 0.001f) {
        const float margin = 10.0f * s;
        const float maxW = std::max(140.0f, W - margin * 2.0f);
        const float maxH = std::max(140.0f, H - margin * 2.0f);
        if (!layoutInit_) {
            panelSize_ = ImVec2(std::min(maxW, 680.0f * s), std::min(maxH, 560.0f * s));
            panelPos_ = ImVec2((W - panelSize_.x) * 0.5f, (H - panelSize_.y) * 0.5f);
            layoutInit_ = true;
        }
        const float minW = std::min(maxW, 520.0f * s);
        const float minH = std::min(maxH, 460.0f * s);
        panelSize_.x = clampf(panelSize_.x, minW, maxW);
        panelSize_.y = clampf(panelSize_.y, minH, maxH);
        panelPos_.x = clampf(panelPos_.x, 0.0f, std::max(0.0f, W - panelSize_.x));
        panelPos_.y = clampf(panelPos_.y, 0.0f, std::max(0.0f, H - panelSize_.y));

        if (!hiddenPosInit_) {
            hiddenPos_ = ImVec2(panelPos_.x + 14.0f * s, panelPos_.y + 14.0f * s);
            hiddenPosInit_ = true;
        }

        const ImVec2 pMin = panelPos_;
        const ImVec2 pMax = ImVec2(panelPos_.x + panelSize_.x, panelPos_.y + panelSize_.y);
        const ImVec2 panelCenter((pMin.x + pMax.x) * 0.5f, (pMin.y + pMax.y) * 0.5f);
        parallaxX_ = approach(parallaxX_, clampf((panelCenter.x - W * 0.5f) / std::max(1.0f, W * 0.5f),
                                                 -1.0f, 1.0f), 2.4f, dt);
        parallaxY_ = approach(parallaxY_, clampf((panelCenter.y - H * 0.5f) / std::max(1.0f, H * 0.5f),
                                                 -1.0f, 1.0f), 2.4f, dt);

        const float showP = 1.0f - hiddenAnim_; // 1 = fully shown, 0 = floating logo
        const float e = easeInOutCubic(showP);
        const float appearE = easeOutCubic(appear_);
        const float panelScale = lerpf(0.12f, 1.0f, e) * lerpf(0.95f, 1.0f, appearE);
        const float panelAlpha = smooth01(0.12f, 0.72f, showP) * smooth01(0.0f, 0.4f, appear_);
        const float moveE = 1.0f - e;
        const float logoD = 46.0f * s;
        const ImVec2 logoCenter(hiddenPos_.x + logoD * 0.5f, hiddenPos_.y + logoD * 0.5f);
        const ImVec2 shift((logoCenter.x - panelCenter.x) * moveE,
                           (logoCenter.y - panelCenter.y) * moveE);

        // Transform the panel bounds so the drop shadow shrinks with the panel
        // instead of hanging around as a full-size blob while it collapses.
        const ImVec2 tpMin(panelCenter.x + (pMin.x - panelCenter.x) * panelScale + shift.x,
                           panelCenter.y + (pMin.y - panelCenter.y) * panelScale + shift.y);
        const ImVec2 tpMax(panelCenter.x + (pMax.x - panelCenter.x) * panelScale + shift.x,
                           panelCenter.y + (pMax.y - panelCenter.y) * panelScale + shift.y);

        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        {
            const int sa = static_cast<int>(72.0f * panelAlpha);
            if (sa > 0) {
                const float shScale = std::max(0.2f, panelScale);
                bg->AddRectFilled(ImVec2(tpMin.x - 9.0f * s * shScale, tpMin.y - 6.0f * s * shScale),
                                  ImVec2(tpMax.x + 9.0f * s * shScale, tpMax.y + 12.0f * s * shScale),
                                  IM_COL32(0, 0, 0, sa), 26.0f * s * shScale);
                bg->AddRectFilled(ImVec2(tpMin.x - 3.0f * s * shScale, tpMin.y - 1.0f * s * shScale),
                                  ImVec2(tpMax.x + 3.0f * s * shScale, tpMax.y + 5.0f * s * shScale),
                                  IM_COL32(0, 0, 0, static_cast<int>(sa * 0.8f)), 21.0f * s * shScale);
            }
        }

        ImGui::SetNextWindowPos(pMin);
        ImGui::SetNextWindowSize(panelSize_);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
        ImGui::Begin("##lm_panel", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(3);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const int vtxStart = dl->VtxBuffer.Size;
        dl->PushClipRect(pMin, pMax, true);

        // Panel surface: dark glass, layered aurora, thin moving light lines,
        // floating particles and a bottom depth gradient. Cost is a handful of
        // gradient quads + small circles, capped by the Background Effects
        // quality setting, so it stays smooth on mobile.
        const float rr = 22.0f * s;
        dl->AddRectFilled(pMin, pMax, gTheme.panelBase, rr);
        {
            const float innerL = pMin.x + rr;
            const float innerR = pMax.x - rr;
            const float innerT = pMin.y + 1.0f;
            const float innerB = pMax.y - 1.0f;
            const float speed = bgAnim_ ? (0.35f + 1.65f * bgSpeed_) : 0.0f;
            const float t = anim_ * speed;
            const float sheenPulse = bgAnim_ ? (0.82f + 0.18f * std::sin(t * 0.55f)) : 0.9f;
            const int sa = static_cast<int>(clampf(150.0f * sheenPulse, 0.0f, 180.0f));
            dl->AddRectFilledMultiColor(
                ImVec2(innerL, innerT),
                ImVec2(innerR, pMin.y + panelSize_.y * 0.52f),
                withA(gTheme.sheenTop, sa), withA(gTheme.sheenTop, sa),
                withA(gTheme.panelBase, 0), withA(gTheme.panelBase, 0));

            if (bgAnim_ && bgQuality_ > 0 && innerR > innerL + 4.0f) {
                auto band = [&](ImU32 color, float phase, float centerFrac,
                                float thickFrac, float alpha) {
                    const float cy = pMin.y + panelSize_.y *
                        (centerFrac + 0.055f * std::sin(t * 0.55f + phase) +
                         0.012f * parallaxY_);
                    const float h = panelSize_.y * thickFrac;
                    const float top = clampf(cy - h * 0.5f, innerT, innerB);
                    const float bot = clampf(cy + h * 0.5f, innerT, innerB);
                    if (bot <= top + 1.0f) return;
                    const float mid = (top + bot) * 0.5f;
                    const int a = static_cast<int>(alpha);
                    dl->AddRectFilledMultiColor(ImVec2(innerL, top), ImVec2(innerR, mid),
                                                withA(color, 0), withA(color, 0),
                                                withA(color, a), withA(color, a));
                    dl->AddRectFilledMultiColor(ImVec2(innerL, mid), ImVec2(innerR, bot),
                                                withA(color, a), withA(color, a),
                                                withA(color, 0), withA(color, 0));
                };
                const int nBands = bgQuality_ >= 3 ? 3 : (bgQuality_ == 2 ? 2 : 1);
                band(gTheme.accent, 0.0f, 0.28f, 0.34f, 22.0f);
                if (nBands >= 2) band(gTheme.accentBright, 2.0f, 0.58f, 0.42f, 13.0f);
                if (nBands >= 3) band(gTheme.glow, 4.1f, 0.82f, 0.28f, 26.0f);

                // Thin light lines drifting across the glass (cyan at Ice theme).
                const int nLines = bgQuality_ >= 3 ? 3 : (bgQuality_ == 2 ? 2 : 1);
                const float lineTop = pMin.y + rr;
                const float lineBot = pMax.y - rr;
                for (int i = 0; i < nLines; ++i) {
                    const float fi = static_cast<float>(i);
                    const float phase = t * (0.16f + 0.03f * fi) + fi * 0.37f;
                    const float fx = 0.5f + 0.42f * std::sin(phase) + 0.04f * parallaxX_;
                    const float lx = innerL + (innerR - innerL) * clampf(fx, 0.0f, 1.0f);
                    const int la = 14 + 10 * static_cast<int>(0.5f + 0.5f * std::sin(t * 0.6f + fi));
                    dl->AddLine(ImVec2(lx, lineTop), ImVec2(lx, lineBot),
                                withA(gTheme.accent, la), 1.1f * s);
                    dl->AddLine(ImVec2(lx, lineTop), ImVec2(lx, lineBot),
                                withA(gTheme.accentBright, la / 2), 3.2f * s);
                }

                // Floating particles / glints with tiny parallax drift.
                const int nGlints = bgQuality_ >= 3 ? 12 : (bgQuality_ == 2 ? 8 : 4);
                for (int i = 0; i < nGlints; ++i) {
                    const float fi = static_cast<float>(i);
                    const float seedX = 0.07f + 0.075f * fi + 0.03f * std::sin(t * 0.17f + fi * 1.7f) +
                                        0.015f * parallaxX_;
                    const float seedY = 0.18f + 0.68f * std::fabs(std::sin(fi * 1.31f + 0.4f)) +
                                        0.04f * std::sin(t * 0.21f + fi * 2.3f) + 0.012f * parallaxY_;
                    const float px = innerL + (innerR - innerL) * (seedX - std::floor(seedX));
                    const float py = pMin.y + panelSize_.y * clampf(seedY, 0.04f, 0.96f);
                    const float radius = (0.9f + 0.45f * static_cast<float>(i % 3)) * s;
                    const int a = 16 + 22 * static_cast<int>(0.5f + 0.5f * std::sin(t * 0.8f + fi * 1.9f));
                    dl->AddCircleFilled(ImVec2(clampf(px, innerL, innerR), clampf(py, innerT, innerB)),
                                        radius + 1.6f * s, Accent(a / 3), 10);
                    dl->AddCircleFilled(ImVec2(clampf(px, innerL, innerR), clampf(py, innerT, innerB)),
                                        radius, withA(gTheme.accentBright, a), 12);
                }

                if (bgQuality_ >= 2) {
                    const float sweepCx = pMin.x + panelSize_.x *
                        (0.5f + 0.34f * std::sin(t * 0.23f + 0.7f) + 0.02f * parallaxX_);
                    const float sweepW = panelSize_.x * 0.22f;
                    const float cx = clampf(sweepCx, innerL, innerR);
                    const float xl = std::max(innerL, sweepCx - sweepW);
                    const float xr = std::min(innerR, sweepCx + sweepW);
                    if (cx > xl + 1.0f) {
                        dl->AddRectFilledMultiColor(ImVec2(xl, pMin.y + rr), ImVec2(cx, pMax.y - rr),
                                                    withA(gTheme.accentBright, 0), withA(gTheme.accentBright, 14),
                                                    withA(gTheme.accentBright, 14), withA(gTheme.accentBright, 0));
                    }
                    if (xr > cx + 1.0f) {
                        dl->AddRectFilledMultiColor(ImVec2(cx, pMin.y + rr), ImVec2(xr, pMax.y - rr),
                                                    withA(gTheme.accentBright, 14), withA(gTheme.accentBright, 0),
                                                    withA(gTheme.accentBright, 0), withA(gTheme.accentBright, 14));
                    }
                }
            }

            // Bottom depth gradient (subtle inner shadow / glass thickness).
            dl->AddRectFilledMultiColor(
                ImVec2(innerL, pMin.y + panelSize_.y * 0.74f),
                ImVec2(innerR, pMax.y - 1.0f),
                withA(gTheme.dark, 0), withA(gTheme.dark, 0),
                withA(gTheme.dark, 88), withA(gTheme.dark, 88));

            // Top glass highlight.
            dl->AddRectFilledMultiColor(ImVec2(pMin.x + rr, pMin.y + 0.5f),
                                        ImVec2(pMax.x - rr, pMin.y + 1.8f * s),
                                        IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 70),
                                        IM_COL32(255, 255, 255, 70), IM_COL32(255, 255, 255, 0));
        }
        // Thin accent edge + white inner hairline + soft inner shadow.
        dl->AddRect(pMin, pMax, IM_COL32(255, 255, 255, 26), rr, 0, 1.0f);
        dl->AddRect(ImVec2(pMin.x + 1.6f * s, pMin.y + 1.6f * s),
                    ImVec2(pMax.x - 1.6f * s, pMax.y - 1.6f * s),
                    IM_COL32(255, 255, 255, 12), rr - 1.6f * s, 0, 1.0f);
        dl->AddRect(ImVec2(pMin.x + 2.5f * s, pMin.y + 2.5f * s),
                    ImVec2(pMax.x - 2.5f * s, pMax.y - 2.5f * s),
                    IM_COL32(0, 0, 0, 52), rr - 2.5f * s, 0, 2.2f * s);

        const float pad = 12.0f * s;
        const float innerX = pMin.x + pad;
        const float innerW = panelSize_.x - pad * 2.0f;
        const float headerH = 68.0f * s;
        const float footerH = 30.0f * s;
        const float gapH = 8.0f * s;
        const float sidebarW = 88.0f * s;
        const float contentGap = 12.0f * s;
        float y = pMin.y + pad;

        // Non-interactive frames: ImGui's disabled flag blocks hover/click
        // (and clears any active id) without mutating the IO state mid-frame.
        ImGui::BeginDisabled(!panelInteractive);

        drawHeader(dl, ImVec2(innerX, y), innerW, headerH, dt);
        y += headerH + gapH;

        const float contentTop = y;
        const float contentBottom = pMax.y - pad - footerH - 4.0f * s;
        const float contentLeft = innerX + sidebarW + contentGap;
        const float contentW = std::max(80.0f * s, innerW - sidebarW - contentGap);
        drawTabs(dl, ImVec2(innerX, y), sidebarW, std::max(0.0f, contentBottom - y), dt);
        const float viewH = std::max(0.0f, contentBottom - contentTop);

        float contentH = 0.0f;
        if (activeTab_ >= 0 && activeTab_ < static_cast<int>(model_.tabs.size())) {
            const Tab& tab = model_.tabs[activeTab_];
            const bool simple = simpleModeOn(state_);
            for (const auto& it : tab.items) {
                if (it.advanced && simple) continue;
                contentH += itemHeight(it, s) + 10.0f * s;
            }
            contentH += 14.0f * s;
        }
        const float maxScroll = std::max(0.0f, contentH - viewH);
        if (panelInteractive && !hexOpen_ &&
            ImGui::IsMouseHoveringRect(ImVec2(contentLeft, contentTop), ImVec2(contentLeft + contentW, contentBottom))) {
            if (io.MouseWheel != 0.0f) {
                scrollTarget_ = clampf(scrollTarget_ - io.MouseWheel * 52.0f * s, 0.0f, maxScroll);
                flingVel_ = 0.0f;
            }
        }
        // Inertia after releasing a drag: keep scrolling and decay to rest.
        if (!scrollDragging_ && std::fabs(flingVel_) > 1.0f) {
            const float before = scrollTarget_;
            scrollTarget_ = clampf(scrollTarget_ + flingVel_ * dt, 0.0f, maxScroll);
            if (scrollTarget_ == before) {
                flingVel_ = 0.0f;
            } else {
                flingVel_ *= std::exp(-3.6f * dt);
                if (std::fabs(flingVel_) < 12.0f) flingVel_ = 0.0f;
            }
        }
        scrollTarget_ = clampf(scrollTarget_, 0.0f, maxScroll);
        scroll_ += (scrollTarget_ - scroll_) * std::min(1.0f, dt * 16.0f);
        if (scroll_ > maxScroll) { scroll_ = maxScroll; scrollTarget_ = maxScroll; }

        dl->PushClipRect(ImVec2(contentLeft, contentTop), ImVec2(contentLeft + contentW, contentBottom), true);
        if (activeTab_ >= 0 && activeTab_ < static_cast<int>(model_.tabs.size())) {
            drawItems(dl, ImVec2(contentLeft, contentTop), contentW, model_.tabs[activeTab_],
                      scroll_, contentTop, contentBottom, dt);
        }
        if (maxScroll > 0.5f) {
            const float fadeH = 22.0f * s;
            dl->AddRectFilledMultiColor(
                ImVec2(contentLeft, contentBottom - fadeH),
                ImVec2(contentLeft + contentW, contentBottom),
                withA(gTheme.panelBase, 0), withA(gTheme.panelBase, 0),
                withA(gTheme.panelBase, 235), withA(gTheme.panelBase, 235));
        }
        dl->PopClipRect();

        // Scrollbar: wider track + thumb so the scroll position is readable.
        if (contentH > viewH && viewH > 0.0f) {
            const float sbX = pMax.x - pad + 2.0f * s;
            const float sbW = 5.0f * s;
            dl->AddRectFilled(ImVec2(sbX, contentTop), ImVec2(sbX + sbW, contentBottom),
                              withA(gTheme.accent, 26), sbW * 0.5f);
            const float barH = std::max(34.0f * s, viewH * viewH / contentH);
            const float t = scroll_ / std::max(1.0f, contentH - viewH);
            const float by = contentTop + t * (viewH - barH);
            dl->AddRectFilled(ImVec2(sbX - 0.5f * s, by),
                              ImVec2(sbX + sbW + 0.5f * s, by + barH),
                              AccentBright(210), sbW * 0.5f);
            dl->AddRect(ImVec2(sbX, by), ImVec2(sbX + sbW, by + barH),
                        withA(gTheme.dark, 140), sbW * 0.5f, 0, 1.0f);
        }

        drawFooter(dl, ImVec2(innerX, pMax.y - pad - footerH), innerW, footerH);
        if (toastT_ > 0.0f) {
            const float a = clampf(toastT_ / 0.35f, 0.0f, 1.0f);
            const float tfs = 12.0f * s;
            const ImVec2 tsz = textSizeMedium(toast_.c_str(), tfs);
            const float tw = tsz.x + 26.0f * s;
            const float th = 30.0f * s;
            const ImVec2 tc(pMin.x + panelSize_.x * 0.5f, pMax.y - pad - footerH - 14.0f * s - th * 0.5f);
            dl->AddRectFilled(ImVec2(tc.x - tw * 0.5f, tc.y - th * 0.5f),
                              ImVec2(tc.x + tw * 0.5f, tc.y + th * 0.5f),
                              withA(gTheme.dark, static_cast<int>(215.0f * a)), th * 0.5f);
            dl->AddRect(ImVec2(tc.x - tw * 0.5f, tc.y - th * 0.5f),
                        ImVec2(tc.x + tw * 0.5f, tc.y + th * 0.5f),
                        withA(gTheme.accent, static_cast<int>(120.0f * a)), th * 0.5f, 0, 1.0f);
            labelMedium(dl, ImVec2(tc.x - tsz.x * 0.5f, tc.y - tsz.y * 0.5f),
                        withA(gTheme.iceSoft, static_cast<int>(255.0f * a)), toast_.c_str(), tfs);
        }

        // Blank-area scroll drag with release velocity for inertial fling
        const bool mouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (!mouseDown) {
            if (scrollDragging_) {
                flingVel_ = scrollDragVel_;
                scrollDragVel_ = 0.0f;
            }
            scrollDragging_ = false;
            sliderActive_ = false;
            pressStart_ = ImVec2(-1.0f, -1.0f);
        } else if (pressStart_.x < 0.0f) {
            pressStart_ = io.MousePos;
        }
        const bool canScroll = maxScroll > 0.5f;
        if (panelInteractive && !hexOpen_ && canScroll && mouseDown && !sliderActive_ && pressStart_.x >= contentLeft &&
            pressStart_.x <= contentLeft + contentW && pressStart_.y >= contentTop &&
            pressStart_.y <= contentBottom) {
            if (scrollDragging_) {
                const float dy = io.MousePos.y - scrollDragLastY_;
                scrollDragLastY_ = io.MousePos.y;
                scrollTarget_ = clampf(scrollTarget_ - dy, 0.0f, maxScroll);
                // Smoothed vertical velocity in px/s; clamped so a wild swipe
                // can't launch the list past the end of its own content.
                const float inst = clampf(-dy / std::max(dt, 0.004f),
                                          -6000.0f * s, 6000.0f * s);
                scrollDragVel_ += (inst - scrollDragVel_) * 0.35f;
                flingVel_ = 0.0f;
            } else if (std::fabs(io.MousePos.y - pressStart_.y) > 4.0f * s) {
                scrollDragging_ = true;
                scrollDragLastY_ = io.MousePos.y;
                scrollDragVel_ = 0.0f;
                flingVel_ = 0.0f;
            }
        }

        // Resize grip, bottom-right corner (disabled while locked)
        drawResizeGrip(dl, pMax, !locked_);
        if (!locked_) {
            const float grip = 58.0f * s;
            ImGui::SetCursorScreenPos(ImVec2(pMax.x - grip, pMax.y - grip));
            ImGui::InvisibleButton("##lm_resize", ImVec2(grip, grip));
            if (ImGui::IsItemActivated()) {
                grabOffset_.x = panelSize_.x - io.MousePos.x;
                grabOffset_.y = panelSize_.y - io.MousePos.y;
            }
            if (ImGui::IsItemActive() && panelInteractive) {
                panelSize_.x = io.MousePos.x + grabOffset_.x;
                panelSize_.y = io.MousePos.y + grabOffset_.y;
            }
        } else {
            grabOffset_ = ImVec2(0.0f, 0.0f);
        }

        ImGui::EndDisabled();

        // Modal hex keypad is drawn after EndDisabled so its buttons stay active
        // while the rest of the panel is interaction-locked.
        drawHexKeypad(dl, pMin, pMax, dt);

        dl->PopClipRect();
        applyVtxTransform(dl, vtxStart, panelCenter, panelScale, panelAlpha * panelOpacity_, shift);
        ImGui::End();

        // Touch rect from the transformed panel bounds
        addTouch(tpMin.x, tpMin.y, tpMax.x, tpMax.y);
    }

    if (logoPresence > 0.001f) {
        drawHiddenWidget(dt);
        const float ld = 46.0f * s;
        const float gap = 8.0f * s;
        const ImVec2 fs = textSize("999 FPS", 10.5f * s);
        const float totalW = ld + gap + (9.0f + 6.0f + 5.0f) * s + fs.x + 9.0f * s;
        addTouch(hiddenPos_.x, hiddenPos_.y, hiddenPos_.x + totalW, hiddenPos_.y + ld);
    }

    if (anyTouch) {
        touchValid_ = true;
        touchX1_ = ux1;
        touchY1_ = uy1;
        touchX2_ = ux2;
        touchY2_ = uy2;
    } else {
        touchValid_ = false;
    }
}

} // namespace lm
