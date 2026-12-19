#include "lm_ui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace lm {

namespace {

// Palette: deep slate glass, cool white text, ice-cyan accent used sparingly.
constexpr ImU32 kColPanelBase    = IM_COL32(10, 12, 17, 250);
constexpr ImU32 kColCard         = IM_COL32(18, 22, 30, 255);
constexpr ImU32 kColCardHover    = IM_COL32(23, 28, 38, 255);
constexpr ImU32 kColSegBg        = IM_COL32(12, 15, 22, 255);
constexpr ImU32 kColText         = IM_COL32(244, 247, 252, 255);
constexpr ImU32 kColAccentTxt    = IM_COL32(176, 192, 212, 255);
constexpr ImU32 kColDim          = IM_COL32(126, 138, 156, 255);
constexpr ImU32 kColFaint        = IM_COL32(94, 105, 122, 255);
constexpr ImU32 kColIceSoft      = IM_COL32(206, 240, 255, 255);
constexpr ImU32 kColTrackOff     = IM_COL32(38, 45, 58, 255);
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

int iconIndexForName(const std::string& name) {
    if (name == "icon_aim.png") return IconAim;
    if (name == "icon_esp.png") return IconEsp;
    if (name == "icon_mem.png") return IconMem;
    if (name == "icon_set.png") return IconSet;
    if (name == "icon_target.png") return IconTarget;
    if (name == "icon_crosshair.png") return IconCrosshair;
    if (name == "icon_eye.png") return IconEye;
    if (name == "icon_hud.png") return IconHud;
    if (name == "icon_lock.png") return IconLock;
    if (name == "icon_info.png") return IconInfo;
    if (name == "icon_radar.png") return IconRadar;
    if (name == "icon_shield.png") return IconShield;
    if (name == "icon_health.png") return IconHealth;
    if (name == "icon_speed.png") return IconSpeed;
    if (name == "icon_box.png") return IconBox;
    if (name == "icon_line.png") return IconLine;
    if (name == "icon_dist.png") return IconDist;
    if (name == "icon_skull.png") return IconSkull;
    return -1;
}

int cardIconIndex(const std::string& key) {
    if (key == "AIM::ENABLE") return IconTarget;
    if (key == "AIM::SHOW_FOV") return IconCrosshair;
    if (key == "AIM::FOV") return IconAim;
    if (key == "AIM::SMOOTH") return IconSpeed;
    if (key == "AIM::TARGET") return IconCrosshair;
    if (key == "ESP::ENABLE") return IconEye;
    if (key == "ESP::BOX") return IconBox;
    if (key == "ESP::LINE") return IconLine;
    if (key == "ESP::NAME") return IconInfo;
    if (key == "ESP::HEALTH") return IconHealth;
    if (key == "ESP::DISTANCE") return IconDist;
    if (key == "ESP::MAX_DIST") return IconRadar;
    if (key == "HUD::FPS") return IconSpeed;
    if (key == "HUD::ENEMIES") return IconSkull;
    if (key == "HUD::CROSSHAIR") return IconCrosshair;
    if (key == "HUD::WATERMARK") return IconInfo;
    if (key == "MENU::ALPHA") return IconEye;
    if (key == "MENU::SCALE") return IconHud;
    if (key == "MENU::LOCK") return IconLock;
    if (key == "MENU::RESET") return IconRadar;
    if (key.rfind("AIM::", 0) == 0) return IconTarget;
    if (key.rfind("ESP::", 0) == 0) return IconEye;
    if (key.rfind("HUD::", 0) == 0) return IconHud;
    if (key.rfind("MENU::", 0) == 0) return IconSet;
    return -1;
}

} // namespace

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

bool loadFonts(float density) {
    (void)density;
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    gFonts.clear();
    static const char* kPaths[] = {
        "/system/fonts/Roboto-Regular.ttf",
        "/system/fonts/Roboto-Medium.ttf",
        "/system/fonts/NotoSans-Regular.ttf",
        "/system/fonts/DroidSans.ttf",
    };
    // ASCII only: the panel labels are English and it keeps the multi-size
    // atlas small enough to upload quickly.
    static const ImWchar kRanges[] = {0x20, 0x7E, 0};
    for (const char* p : kPaths) {
        if (FILE* f = fopen(p, "rb")) {
            fclose(f);
            bool ok = true;
            // Every integer pixel size up to the largest title size. label()
            // snaps to these exact sizes so glyphs are never resampled.
            for (int px = 8; px <= 38; ++px) {
                ImFontConfig cfg;
                cfg.OversampleH = 1;
                cfg.OversampleV = 1;
                cfg.PixelSnapH = true;
                ImFont* font = io.Fonts->AddFontFromFileTTF(
                    p, static_cast<float>(px), &cfg, kRanges);
                if (!font) { ok = false; break; }
                gFonts.push_back(font);
            }
            if (ok && !gFonts.empty()) {
                io.Fonts->Build();
                return true;
            }
            io.Fonts->Clear();
            gFonts.clear();
        }
    }
    gFonts.clear();
    io.Fonts->AddFontDefault();
    io.Fonts->Build();
    return false;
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

bool Ui::toggleWidget(const char* id, const Rect& r, float anim) {
    ImGui::PushID(id);
    ImGui::SetCursorScreenPos(r.Min);
    ImGui::InvisibleButton("##sw", ImVec2(r.GetWidth(), r.GetHeight()));
    const bool clicked = ImGui::IsItemClicked();
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float s = effScale();
    const float h = 30.0f * s;
    const float w = 54.0f * s;
    const float x = r.Max.x - w;
    const float y = r.Min.y + (r.GetHeight() - h) * 0.5f;
    const float t = clampf(anim, 0.0f, 1.0f);
    const float hov = hovered ? 1.0f : 0.0f;

    const ImU32 track = lerpColor(IM_COL32(40, 47, 60, 255), IM_COL32(132, 220, 255, 255), t);
    if (t > 0.01f) {
        dl->AddRectFilled(ImVec2(x - 3.5f * s, y - 3.5f * s),
                          ImVec2(x + w + 3.5f * s, y + h + 3.5f * s),
                          IM_COL32(126, 224, 255, static_cast<int>(30.0f * t)), (h + 7.0f * s) * 0.5f);
    }
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), track, h * 0.5f);
    dl->AddRect(ImVec2(x, y), ImVec2(x + w, y + h),
                IM_COL32(255, 255, 255,
                         static_cast<int>(lerpf(26.0f, 90.0f, t) + 26.0f * hov)),
                h * 0.5f, 0, 1.0f);

    const float kr = 12.0f * s;
    const float kx = x + h * 0.5f + t * (w - h);
    const float ky = y + h * 0.5f;
    dl->AddCircleFilled(ImVec2(kx, ky + 1.5f * s), kr, IM_COL32(0, 0, 0, 70), 32);
    const ImU32 knobCol = lerpColor(IM_COL32(198, 207, 221, 255), IM_COL32(11, 15, 22, 255), t);
    dl->AddCircleFilled(ImVec2(kx, ky), kr, knobCol, 32);
    return clicked;
}

bool Ui::sliderWidget(const char* id, const Rect& r, int lo, int hi, int& value) {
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
    const float frac = hi > lo ? static_cast<float>(value - lo) / static_cast<float>(hi - lo) : 0.0f;
    const float cy = r.GetCenter().y;
    const float trackH = 6.0f * s;
    const ImVec2 tMin(r.Min.x, cy - trackH * 0.5f);
    const ImVec2 tMax(r.Max.x, cy + trackH * 0.5f);
    dl->AddRectFilled(tMin, tMax, kColTrackOff, trackH * 0.5f);
    dl->AddRect(tMin, tMax, IM_COL32(255, 255, 255, 14), trackH * 0.5f, 0, 1.0f);

    const float fillX = r.Min.x + r.GetWidth() * frac;
    if (fillX > r.Min.x + 1.0f) {
        dl->AddRectFilled(tMin, ImVec2(fillX, tMax.y), IM_COL32(126, 220, 255, 255), trackH * 0.5f);
        dl->AddRectFilled(ImVec2(r.Min.x, cy - 1.6f * s), ImVec2(fillX - 2.0f * s, cy - 0.6f * s),
                          IM_COL32(230, 248, 255, 190), 0.5f * s);
    }
    const float kr = (active || hovered ? 11.0f : 9.0f) * s;
    const ImVec2 knob(fillX, cy);
    if (active || hovered) {
        dl->AddCircleFilled(knob, kr + 8.0f * s, IM_COL32(126, 224, 255, 34), 40);
    }
    dl->AddCircleFilled(ImVec2(knob.x, knob.y + 1.5f * s), kr, IM_COL32(0, 0, 0, 80), 40);
    dl->AddCircleFilled(knob, kr, IM_COL32(244, 249, 255, 255), 40);
    dl->AddCircleFilled(knob, kr * 0.36f, IM_COL32(20, 70, 100, 255), 24);
    return changed;
}

int Ui::radioWidget(const char* id, const char* key, const Rect& r,
                    const std::vector<std::string>& opts, int value, bool& changed, float dt) {
    changed = false;
    if (opts.empty()) return value;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float s = effScale();
    const float rad = 11.0f * s;
    dl->AddRectFilled(r.Min, r.Max, IM_COL32(10, 13, 19, 255), rad);
    dl->AddRect(r.Min, r.Max, IM_COL32(255, 255, 255, 18), rad, 0, 1.0f);

    const float inset = 3.0f * s;
    const int n = static_cast<int>(opts.size());
    const float cellW = (r.GetWidth() - inset * 2.0f) / static_cast<float>(n);
    const float cellH = r.GetHeight() - inset * 2.0f;
    const float fs = 12.5f * s;

    std::string slideKey = key ? key : id;
    auto itSlide = radioSlide_.find(slideKey);
    if (itSlide == radioSlide_.end()) {
        itSlide = radioSlide_.emplace(slideKey, static_cast<float>(value)).first;
    }
    float& slide = itSlide->second;
    slide = approach(slide, static_cast<float>(value), 18.0f, dt);

    {
        const float hx = r.Min.x + inset + slide * cellW;
        const Rect hi(ImVec2(hx, r.Min.y + inset), ImVec2(hx + cellW, r.Min.y + inset + cellH));
        dl->AddRectFilled(hi.Min, hi.Max, IM_COL32(232, 244, 255, 255), 8.0f * s);
        dl->AddRect(hi.Min, hi.Max, IM_COL32(255, 255, 255, 160), 8.0f * s, 0, 1.0f);
    }

    int out = value;
    for (int i = 0; i < n; ++i) {
        ImGui::PushID(id);
        ImGui::PushID(i);
        const Rect rr(ImVec2(r.Min.x + inset + i * cellW, r.Min.y + inset),
                      ImVec2(r.Min.x + inset + (i + 1) * cellW, r.Min.y + inset + cellH));
        ImGui::SetCursorScreenPos(rr.Min);
        ImGui::InvisibleButton("##rb", ImVec2(rr.GetWidth(), rr.GetHeight()));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked() && out != i) { out = i; changed = true; }
        const float prox = clampf(1.0f - std::fabs(slide - static_cast<float>(i)), 0.0f, 1.0f);
        const ImU32 txt = lerpColor(hovered ? kColAccentTxt : kColDim, IM_COL32(10, 16, 24, 255), prox);
        const ImVec2 ts = textSize(opts[i].c_str(), fs);
        label(dl, ImVec2(rr.GetCenter().x - ts.x * 0.5f, rr.GetCenter().y - ts.y * 0.5f),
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
    dl->AddRectFilled(r.Min, r.Max, IM_COL32(19, 24, 34, 255), rad);
    dl->AddRectFilledMultiColor(ImVec2(r.Min.x + rad * 0.5f, r.Min.y + 1.0f),
                                ImVec2(r.Max.x - rad * 0.5f, r.Min.y + height * 0.62f),
                                IM_COL32(52, 68, 94, 130), IM_COL32(52, 68, 94, 130),
                                IM_COL32(19, 24, 34, 0), IM_COL32(19, 24, 34, 0));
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
                        IM_COL32(126, 224, 255, static_cast<int>(14.0f + 10.0f * pulse)), 48);
    dl->AddCircleFilled(lc, d * 0.5f, IM_COL32(11, 15, 22, 255), 48);
    if (tex_.logo) {
        dl->AddImageRounded(toTex(tex_.logo),
                            ImVec2(lc.x - d * 0.5f + 4.0f * s, lc.y - d * 0.5f + 4.0f * s),
                            ImVec2(lc.x + d * 0.5f - 4.0f * s, lc.y + d * 0.5f - 4.0f * s),
                            ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 255),
                            (d - 8.0f * s) * 0.5f);
    } else {
        const ImVec2 lsz = textSize("LM", 15.0f * s);
        label(dl, ImVec2(lc.x - lsz.x * 0.5f, lc.y - lsz.y * 0.5f), kColText, "LM", 15.0f * s);
    }
    dl->AddCircle(lc, d * 0.5f, IM_COL32(170, 225, 255, 130), 48, 1.5f * s);

    const float tx = r.Min.x + pad + d + 12.0f * s;
    float titleSize = 22.0f * s;
    float subSize = 11.5f * s;
    const float lineGap = 3.0f * s;
    // Keep the two header lines clear of the LIVE pill/lock/hide cluster.
    const float textMaxW = std::max(40.0f, width - (pad + d + 12.0f * s) - 172.0f * s);
    ImVec2 ts = textSize(model_.title.c_str(), titleSize);
    if (ts.x > textMaxW) {
        titleSize *= textMaxW / ts.x;
        ts = textSize(model_.title.c_str(), titleSize);
    }
    ImVec2 ss = textSize(model_.subtitle.c_str(), subSize);
    if (ss.x > textMaxW) {
        subSize *= textMaxW / ss.x;
        ss = textSize(model_.subtitle.c_str(), subSize);
    }
    const float totalH = ts.y + lineGap + ss.y;
    const float ty = r.Min.y + (height - totalH) * 0.5f;
    label(dl, ImVec2(tx, ty), kColText, model_.title.c_str(), titleSize);
    label(dl, ImVec2(tx, ty + ts.y + lineGap), kColAccentTxt, model_.subtitle.c_str(), subSize);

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
    hideHover_ = approach(hideHover_, hideHoverNow ? 1.0f : 0.0f, 16.0f, dt);
    const float hs = 1.0f + 0.09f * hideHover_;
    dl->AddCircleFilled(hc, hideD * 0.5f * hs,
                        lerpColor(IM_COL32(255, 255, 255, 12), IM_COL32(160, 224, 255, 40), hideHover_), 48);
    dl->AddCircle(hc, hideD * 0.5f * hs,
                  lerpColor(IM_COL32(255, 255, 255, 44), IM_COL32(160, 224, 255, 190), hideHover_),
                  48, 1.5f * s);
    const ImU32 iconCol = lerpColor(kColAccentTxt, kColText, hideHover_);
    dl->AddLine(ImVec2(hc.x - 6.0f * s, hc.y), ImVec2(hc.x + 6.0f * s, hc.y), iconCol, 2.0f * s);

    // LIVE pill left of the hide button
    const char* live = "LIVE";
    const float liveFs = 10.5f * s;
    const ImVec2 ls = textSize(live, liveFs);
    const float pillH = 26.0f * s;
    const float pillW = (9.0f + 6.0f + 5.0f) * s + ls.x + 10.0f * s;
    const Rect pill(ImVec2(hideRect.Min.x - 10.0f * s - pillW, r.Min.y + (height - pillH) * 0.5f),
                    ImVec2(hideRect.Min.x - 10.0f * s, r.Min.y + (height + pillH) * 0.5f));
    dl->AddRectFilled(pill.Min, pill.Max, IM_COL32(126, 224, 255, 16), pillH * 0.5f);
    dl->AddRect(pill.Min, pill.Max, IM_COL32(160, 224, 255, 70), pillH * 0.5f, 0, 1.0f);
    const float pulse2 = 0.5f + 0.5f * std::sin(anim_ * 3.2f);
    const ImVec2 dot(pill.Min.x + 11.0f * s, pill.GetCenter().y);
    dl->AddCircleFilled(dot, 5.0f * s,
                        IM_COL32(126, 224, 255, static_cast<int>(20.0f + 26.0f * pulse2)), 24);
    dl->AddCircleFilled(dot, 3.0f * s, IM_COL32(144, 232, 255, 255), 24);
    label(dl, ImVec2(pill.Min.x + 19.0f * s, pill.GetCenter().y - ls.y * 0.5f), kColText, live, liveFs);

    // Lock button: toggles panel drag/resize so the panel can't be moved
    // by mistake mid-game.
    const float lockD = 34.0f * s;
    const float lockHit = std::max(44.0f * s, lockD + 10.0f * s);
    const ImVec2 lkc(pill.Min.x - 8.0f * s - lockD * 0.5f, r.GetCenter().y);
    const Rect lockHitRect(ImVec2(lkc.x - lockHit * 0.5f, lkc.y - lockHit * 0.5f),
                           ImVec2(lkc.x + lockHit * 0.5f, lkc.y + lockHit * 0.5f));
    const bool lockHoverNow = io.MousePos.x >= lockHitRect.Min.x && io.MousePos.x <= lockHitRect.Max.x &&
                              io.MousePos.y >= lockHitRect.Min.y && io.MousePos.y <= lockHitRect.Max.y;
    lockHover_ = approach(lockHover_, lockHoverNow ? 1.0f : 0.0f, 16.0f, dt);
    {
        const float lk = locked_ ? 1.0f : 0.0f;
        const float lhov = lockHover_ * 0.35f + (locked_ ? 0.65f : 0.0f);
        dl->AddCircleFilled(lkc, lockD * 0.5f * (1.0f + 0.09f * lockHover_),
                            lerpColor(IM_COL32(255, 255, 255, 12),
                                      IM_COL32(126, 224, 255, 46), lhov), 48);
        dl->AddCircle(lkc, lockD * 0.5f * (1.0f + 0.09f * lockHover_),
                      lerpColor(IM_COL32(255, 255, 255, 44),
                                IM_COL32(160, 224, 255, 200), lhov), 48, 1.5f * s);
        const ImU32 lc = lerpColor(kColAccentTxt, kColIceSoft, lhov);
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
                            locked_ ? IM_COL32(12, 18, 28, 255) : IM_COL32(12, 18, 28, 220), 12);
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
        std::snprintf(fpsBuf, sizeof(fpsBuf), "%.0f FPS", fps_);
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
    const Rect bar(pos, ImVec2(pos.x + width, pos.y + height));
    dl->AddRectFilled(bar.Min, bar.Max, kColSegBg, 14.0f * s);
    dl->AddRect(bar.Min, bar.Max, IM_COL32(255, 255, 255, 18), 14.0f * s, 0, 1.0f);

    const float inset = 4.0f * s;
    const float cellW = (width - inset * 2.0f) / static_cast<float>(n);
    const float cellH = height - inset * 2.0f;
    if (!tabSlideInit_) {
        tabSlide_ = static_cast<float>(clampi(activeTab_, 0, n - 1));
        tabSlideInit_ = true;
    }
    const float targetIdx = static_cast<float>(clampi(activeTab_, 0, n - 1));
    tabSlide_ = approach(tabSlide_, targetIdx, 18.0f, dt);

    {
        const float px = bar.Min.x + inset + tabSlide_ * cellW;
        const Rect pill(ImVec2(px, bar.Min.y + inset), ImVec2(px + cellW, bar.Min.y + inset + cellH));
        dl->AddRectFilled(pill.Min, pill.Max, IM_COL32(255, 255, 255, 16), 10.0f * s);
        dl->AddRect(pill.Min, pill.Max, IM_COL32(160, 224, 255, 110), 10.0f * s, 0, 1.2f * s);
    }

    for (int i = 0; i < n; ++i) {
        ImGui::PushID(i);
        const Rect cell(ImVec2(bar.Min.x + inset + static_cast<float>(i) * cellW, bar.Min.y + inset),
                        ImVec2(bar.Min.x + inset + static_cast<float>(i + 1) * cellW, bar.Min.y + inset + cellH));
        ImGui::SetCursorScreenPos(cell.Min);
        ImGui::InvisibleButton("##tab", ImVec2(cell.GetWidth(), cell.GetHeight()));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked() && activeTab_ != i) {
            activeTab_ = i;
            scrollTarget_ = 0.0f;
            scroll_ = 0.0f;
            pressStart_ = ImVec2(-1.0f, -1.0f);
            scrollDragging_ = false;
        }
        const bool sel = i == activeTab_;
        const auto& tab = model_.tabs[i];
        const float fs = 12.0f * s;
        const ImVec2 ts = textSize(tab.name.c_str(), fs);
        const float is = 18.0f * s;
        const int tabIcon = iconIndexForName(tab.icon);
        const bool hasIcon = (tabIcon >= 0 && tex_.icons[tabIcon] != 0);
        const float contentW = (hasIcon ? is + 6.0f * s : 0.0f) + ts.x;
        const float startX = cell.GetCenter().x - contentW * 0.5f;
        const ImU32 textCol = sel ? kColText : (hovered ? kColAccentTxt : kColDim);
        if (hasIcon) {
            dl->AddImage(toTex(tex_.icons[tabIcon]),
                         ImVec2(startX, cell.GetCenter().y - is * 0.5f),
                         ImVec2(startX + is, cell.GetCenter().y + is * 0.5f),
                         ImVec2(0, 0), ImVec2(1, 1),
                         sel ? IM_COL32(210, 240, 255, 255)
                             : (hovered ? IM_COL32(255, 255, 255, 200) : IM_COL32(255, 255, 255, 120)));
        }
        label(dl, ImVec2(startX + (hasIcon ? is + 6.0f * s : 0.0f), cell.GetCenter().y - ts.y * 0.5f),
              textCol, tab.name.c_str(), fs);
        ImGui::PopID();
    }
}

void Ui::drawItems(ImDrawList* dl, const ImVec2& pos, float width, const Tab& tab,
                   float scroll, float viewTop, float viewBottom, float dt) {
    const float s = effScale();
    const float cardH = 68.0f * s;
    const float gap = 10.0f * s;
    const float padX = 16.0f * s;
    const float headerH = 32.0f * s;
    const float labelFs = 15.5f * s;
    const float valueFs = 14.0f * s;
    float cy = pos.y - scroll;

    for (size_t idx = 0; idx < tab.items.size(); ++idx) {
        const MenuItem& it = tab.items[idx];
        if (it.type == ItemType::Header) {
            const float top = cy, bottom = cy + headerH;
            if (bottom > viewTop && top < viewBottom) {
                const float hs = 11.0f * s;
                const ImVec2 ts = textSize(it.label.c_str(), hs);
                const float midY = cy + headerH * 0.5f;
                const int hidx = iconIndexForName(it.icon);
                const bool hasHIcon = (hidx >= 0 && tex_.icons[hidx] != 0);
                float hx = pos.x + 12.0f * s;
                const float hIconSize = 15.0f * s;
                if (hasHIcon) {
                    hx = pos.x + 2.0f * s;
                    dl->AddImage(toTex(tex_.icons[hidx]),
                                 ImVec2(hx, midY - hIconSize * 0.5f),
                                 ImVec2(hx + hIconSize, midY + hIconSize * 0.5f),
                                 ImVec2(0, 0), ImVec2(1, 1), IM_COL32(206, 240, 255, 240));
                    hx += hIconSize + 7.0f * s;
                } else {
                    dl->AddRectFilled(ImVec2(pos.x + 2.0f * s, midY - 7.0f * s),
                                      ImVec2(pos.x + 5.0f * s, midY + 7.0f * s),
                                      IM_COL32(126, 224, 255, 220), 1.5f * s);
                }
                label(dl, ImVec2(hx, midY - ts.y * 0.5f), kColAccentTxt,
                      it.label.c_str(), hs);
                const float lineX = hx + ts.x + 10.0f * s;
                if (lineX < pos.x + width - 4.0f * s) {
                    dl->AddLine(ImVec2(lineX, midY), ImVec2(pos.x + width, midY), kColHairline, 1.0f);
                }
            }
            cy += headerH + gap;
            continue;
        }

        const float top = cy, bottom = cy + cardH;
        const bool visible = bottom > viewTop && top < viewBottom;
        if (visible) {
            ImGui::PushID(static_cast<int>(idx));
            const Rect card(ImVec2(pos.x, top), ImVec2(pos.x + width, bottom));
            const bool hovered = ImGui::IsMouseHoveringRect(card.Min, card.Max);
            const int animKey = activeTab_ * 1000 + static_cast<int>(idx);
            float& hov = cardAnim_[animKey];
            approach(hov, hovered ? 1.0f : 0.0f, 14.0f, dt);

            const float rad = 14.0f * s;
            dl->AddRectFilled(card.Min, card.Max, lerpColor(kColCard, kColCardHover, hov), rad);
            if (hov > 0.01f) {
                const int ha = static_cast<int>(34.0f * hov);
                dl->AddRectFilledMultiColor(ImVec2(card.Min.x + rad * 0.6f, card.Min.y + 1.0f),
                                            ImVec2(card.Max.x - rad * 0.6f, card.Min.y + cardH * 0.75f),
                                            IM_COL32(126, 200, 255, ha), IM_COL32(126, 200, 255, ha),
                                            IM_COL32(126, 200, 255, 0), IM_COL32(126, 200, 255, 0));
            }
            dl->AddRect(card.Min, card.Max,
                        lerpColor(IM_COL32(255, 255, 255, 20), IM_COL32(150, 215, 255, 96), hov),
                        rad, 0, 1.0f);

            const int cIcon = cardIconIndex(it.key);
            const bool hasCIcon = (cIcon >= 0 && tex_.icons[cIcon] != 0);
            const float iconW = 18.0f * s;
            const float iconLead = hasCIcon ? iconW + 8.0f * s : 0.0f;
            if (hasCIcon) {
                float iconY = top + 10.0f * s;
                if (it.type == ItemType::Toggle) iconY = top + (cardH - iconW) * 0.5f;
                if (it.type == ItemType::Button) iconY = top + (cardH - iconW) * 0.5f;
                dl->AddImage(toTex(tex_.icons[cIcon]),
                             ImVec2(pos.x + padX, iconY),
                             ImVec2(pos.x + padX + iconW, iconY + iconW),
                             ImVec2(0, 0), ImVec2(1, 1),
                             IM_COL32(190, 230, 255, 215));
            }

            if (it.type == ItemType::Button) {
                const Rect br(ImVec2(pos.x + padX + iconLead, top + 11.0f * s),
                              ImVec2(pos.x + width - padX, bottom - 11.0f * s));
                ImGui::SetCursorScreenPos(br.Min);
                ImGui::InvisibleButton("##btn", ImVec2(br.GetWidth(), br.GetHeight()));
                const bool bHover = ImGui::IsItemHovered();
                const bool bClick = ImGui::IsItemClicked();
                dl->AddRectFilled(br.Min, br.Max,
                                  bHover ? IM_COL32(126, 224, 255, 54) : IM_COL32(126, 224, 255, 24),
                                  10.0f * s);
                dl->AddRect(br.Min, br.Max, IM_COL32(160, 224, 255, bHover ? 190 : 110),
                            10.0f * s, 0, 1.0f);
                const float bfs = 13.5f * s;
                const ImVec2 bs = textSize(it.label.c_str(), bfs);
                label(dl, ImVec2(br.GetCenter().x - bs.x * 0.5f, br.GetCenter().y - bs.y * 0.5f),
                      kColIceSoft, it.label.c_str(), bfs);
                if (bClick && it.key == "MENU::RESET") {
                    resetAllSettings();
                }
                ImGui::PopID();
                cy += cardH + gap;
                continue;
            }

            int& val = state_.values[it.key];
            if (it.type == ItemType::Toggle) {
                float& anim = toggleAnim_[it.key];
                approach(anim, val ? 1.0f : 0.0f, 18.0f, dt);
                if (anim > 0.01f) {
                    dl->AddRectFilled(ImVec2(card.Min.x + 4.0f * s, card.Min.y + 12.0f * s),
                                      ImVec2(card.Min.x + 7.0f * s, card.Max.y - 12.0f * s),
                                      IM_COL32(126, 224, 255, static_cast<int>(200.0f * anim)), 1.5f * s);
                }
                const ImVec2 ls = textSize(it.label.c_str(), labelFs);
                label(dl, ImVec2(pos.x + padX + iconLead, card.Min.y + (cardH - ls.y) * 0.5f),
                      kColText, it.label.c_str(), labelFs);
                const Rect right(ImVec2(pos.x + width - padX - 54.0f * s, card.Min.y),
                                 ImVec2(pos.x + width - padX, card.Max.y));
                if (toggleWidget("t", right, anim)) {
                    val = val ? 0 : 1;
                    sink_.onToggle(it.key, val != 0);
                }
            } else if (it.type == ItemType::Seekbar) {
                const ImVec2 ls = textSize(it.label.c_str(), labelFs);
                const float labelY = card.Min.y + 11.0f * s;
                label(dl, ImVec2(pos.x + padX + iconLead, labelY), kColText, it.label.c_str(), labelFs);
                char buf[24];
                std::snprintf(buf, sizeof(buf), "%d", val);
                const ImVec2 vs = textSize(buf, valueFs);
                const float chipH = 24.0f * s;
                const float chipW = vs.x + 18.0f * s;
                const Rect chip(ImVec2(card.Max.x - padX - chipW, labelY + (ls.y - chipH) * 0.5f),
                                ImVec2(card.Max.x - padX, labelY + (ls.y + chipH) * 0.5f));
                dl->AddRectFilled(chip.Min, chip.Max, IM_COL32(255, 255, 255, 12), chipH * 0.5f);
                dl->AddRect(chip.Min, chip.Max, IM_COL32(160, 224, 255, 60), chipH * 0.5f, 0, 1.0f);
                label(dl, ImVec2(chip.Min.x + 9.0f * s, chip.GetCenter().y - vs.y * 0.5f),
                      kColIceSoft, buf, valueFs);
                const Rect sr(ImVec2(pos.x + padX, card.Min.y + 38.0f * s),
                              ImVec2(card.Max.x - padX, card.Max.y - 8.0f * s));
                if (sliderWidget("s", sr, it.minValue, it.maxValue, val)) {
                    sink_.onSlider(it.key, val);
                }
            } else if (it.type == ItemType::Radio) {
                label(dl, ImVec2(pos.x + padX + iconLead, card.Min.y + 9.0f * s), kColText, it.label.c_str(), labelFs);
                const Rect rr(ImVec2(pos.x + padX, card.Min.y + 33.0f * s),
                              ImVec2(card.Max.x - padX, card.Max.y - 9.0f * s));
                bool changed = false;
                const int nv = radioWidget("r", it.key.c_str(), rr, it.options, val, changed, dt);
                if (changed) {
                    val = nv;
                    sink_.onRadio(it.key, val);
                }
            }
            ImGui::PopID();
        }
        cy += cardH + gap;
    }
}

void Ui::drawFooter(ImDrawList* dl, const ImVec2& pos, float width, float height) {
    const float s = effScale();
    dl->AddLine(ImVec2(pos.x, pos.y + 1.0f), ImVec2(pos.x + width, pos.y + 1.0f), kColHairline, 1.0f);
    const float midY = pos.y + 1.0f + (height - 1.0f) * 0.5f;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.0f FPS", fps_);
    const float fs = 10.5f * s;
    const ImVec2 ts = textSize(buf, fs);
    label(dl, ImVec2(pos.x + 2.0f * s, midY - ts.y * 0.5f), kColDim, buf, fs);

    const char* hint = locked_ ? "LOCKED  ·  POSITION FIXED"
                              : (bridgeOn_ ? "DRAG HEADER  ·  RESIZE CORNER"
                                           : "BRIDGE OFFLINE  ·  CHECK MODULE");
    const ImVec2 hs = textSize(hint, fs);
    label(dl, ImVec2(pos.x + width - 2.0f * s - hs.x, midY - hs.y * 0.5f), kColFaint, hint, fs);

    // Live FPS sparkline between the readout and the hint.
    const float gx = pos.x + 2.0f * s + ts.x + 12.0f * s;
    const float gW = std::min(140.0f * s,
                              pos.x + width - 2.0f * s - hs.x - 14.0f * s - gx);
    const float gH = height * 0.62f;
    if (gW > 26.0f * s && fpsCount_ > 1) {
        const float top = midY - gH * 0.5f;
        const float bot = midY + gH * 0.5f;
        dl->AddLine(ImVec2(gx, bot), ImVec2(gx + gW, bot), IM_COL32(255, 255, 255, 14), 1.0f);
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
            const ImVec2 p(gx + gW - static_cast<float>(fpsCount_ - 1 - i) * stepX,
                           bot - t * (bot - top));
            if (i > 0) dl->AddLine(prev, p, IM_COL32(140, 226, 255, 165), 1.5f * s);
            prev = p;
        }
        dl->AddCircleFilled(prev, 2.2f * s, IM_COL32(170, 238, 255, 235), 12);
    }
}

void Ui::drawResizeGrip(ImDrawList* dl, const ImVec2& corner, bool enabled) {
    const float s = effScale();
    const ImU32 col = enabled ? IM_COL32(160, 210, 255, 150) : IM_COL32(160, 210, 255, 46);
    for (int i = 0; i < 3; ++i) {
        const float off = (7.0f + static_cast<float>(i) * 5.5f) * s;
        dl->AddLine(ImVec2(corner.x - off, corner.y - 6.0f * s),
                    ImVec2(corner.x - 6.0f * s, corner.y - off),
                    col, 1.6f * s);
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
    std::snprintf(fpsBuf, sizeof(fpsBuf), "%.0f FPS", fps_);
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
                        IM_COL32(126, 224, 255, static_cast<int>(16.0f + 12.0f * pulse)), 56);
    dl->AddCircleFilled(c, r + 2.0f * s, IM_COL32(0, 0, 0, 90), 56);
    dl->AddCircleFilled(c, r, IM_COL32(12, 16, 23, 246), 56);
    if (tex_.logo) {
        dl->AddImageRounded(toTex(tex_.logo),
                            ImVec2(c.x - r + 3.0f * s, c.y - r + 3.0f * s),
                            ImVec2(c.x + r - 3.0f * s, c.y + r - 3.0f * s),
                            ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 255), r - 3.0f * s);
    } else {
        const ImVec2 lsz = textSize("LM", 16.0f * s);
        label(dl, ImVec2(c.x - lsz.x * 0.5f, c.y - lsz.y * 0.5f), kColText, "LM", 16.0f * s);
    }
    dl->AddCircle(c, r, IM_COL32(170, 225, 255, 150), 56, 1.5f * s);

    const Rect pill(ImVec2(hiddenPos_.x + d + gap, hiddenPos_.y + (totalH - pillH) * 0.5f),
                    ImVec2(hiddenPos_.x + d + gap + pillW, hiddenPos_.y + (totalH + pillH) * 0.5f));
    dl->AddRectFilled(pill.Min, pill.Max, IM_COL32(12, 16, 23, 235), pillH * 0.5f);
    dl->AddRect(pill.Min, pill.Max, IM_COL32(160, 220, 255, 55), pillH * 0.5f, 0, 1.0f);
    const ImVec2 dot(pill.Min.x + 11.0f * s, pill.GetCenter().y);
    dl->AddCircleFilled(dot, 5.2f * s,
                        IM_COL32(126, 224, 255, static_cast<int>(26.0f + 18.0f * pulse)), 24);
    dl->AddCircleFilled(dot, 3.0f * s, IM_COL32(144, 232, 255, 255), 24);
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
    {
        auto sval = [this](const char* k, int def) {
            auto it = state_.values.find(k);
            return it == state_.values.end() ? def : it->second;
        };
        const float targetUi = clampf(static_cast<float>(sval("MENU::SCALE", 100)) / 100.0f, 0.7f, 1.3f);
        uiScale_ = approach(uiScale_, targetUi, 14.0f, dt);
        const float targetAlpha = clampf(static_cast<float>(sval("MENU::ALPHA", 92)) / 100.0f, 0.4f, 1.0f);
        panelOpacity_ = approach(panelOpacity_, targetAlpha, 14.0f, dt);
        locked_ = sval("MENU::LOCK", 0) != 0;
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
    const bool panelInteractive = !hidden_ && hiddenAnim_ <= 0.0005f;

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
            panelSize_ = ImVec2(std::min(maxW, 520.0f * s), std::min(maxH, 820.0f * s));
            panelPos_ = ImVec2((W - panelSize_.x) * 0.5f, (H - panelSize_.y) * 0.5f);
            layoutInit_ = true;
        }
        const float minW = std::min(maxW, 360.0f * s);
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

        // Panel surface
        const float rr = 22.0f * s;
        dl->AddRectFilled(pMin, pMax, kColPanelBase, rr);
        {
            const float sheenX = rr * 0.72f;
            dl->AddRectFilledMultiColor(ImVec2(pMin.x + sheenX, pMin.y + 1.0f),
                                        ImVec2(pMax.x - sheenX, pMin.y + panelSize_.y * 0.52f),
                                        IM_COL32(30, 39, 56, 170), IM_COL32(30, 39, 56, 170),
                                        IM_COL32(10, 12, 17, 0), IM_COL32(10, 12, 17, 0));
            dl->AddRectFilledMultiColor(ImVec2(pMin.x + rr, pMin.y + 0.5f),
                                        ImVec2(pMax.x - rr, pMin.y + 1.8f * s),
                                        IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 64),
                                        IM_COL32(255, 255, 255, 64), IM_COL32(255, 255, 255, 0));
        }
        dl->AddRect(pMin, pMax, IM_COL32(255, 255, 255, 30), rr, 0, 1.0f);
        dl->AddRect(ImVec2(pMin.x + 1.6f * s, pMin.y + 1.6f * s),
                    ImVec2(pMax.x - 1.6f * s, pMax.y - 1.6f * s),
                    IM_COL32(255, 255, 255, 9), rr - 1.6f * s, 0, 1.0f);

        const float pad = 12.0f * s;
        const float innerX = pMin.x + pad;
        const float innerW = panelSize_.x - pad * 2.0f;
        const float headerH = 78.0f * s;
        const float tabsH = 46.0f * s;
        const float footerH = 30.0f * s;
        const float gapH = 10.0f * s;
        const float gapT = 12.0f * s;
        float y = pMin.y + pad;

        // Non-interactive frames: ImGui's disabled flag blocks hover/click
        // (and clears any active id) without mutating the IO state mid-frame.
        ImGui::BeginDisabled(!panelInteractive);

        drawHeader(dl, ImVec2(innerX, y), innerW, headerH, dt);
        y += headerH + gapH;
        drawTabs(dl, ImVec2(innerX, y), innerW, tabsH, dt);
        y += tabsH + gapT;

        const float contentTop = y;
        const float contentBottom = pMax.y - pad - footerH - 4.0f * s;
        const float viewH = std::max(0.0f, contentBottom - contentTop);

        float contentH = 0.0f;
        if (activeTab_ >= 0 && activeTab_ < static_cast<int>(model_.tabs.size())) {
            const Tab& tab = model_.tabs[activeTab_];
            for (const auto& it : tab.items) {
                contentH += (it.type == ItemType::Header ? 32.0f : 68.0f) * s + 10.0f * s;
            }
        }
        const float maxScroll = std::max(0.0f, contentH - viewH);
        if (panelInteractive &&
            ImGui::IsMouseHoveringRect(ImVec2(pMin.x, contentTop), ImVec2(pMax.x, contentBottom))) {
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

        dl->PushClipRect(ImVec2(innerX, contentTop), ImVec2(innerX + innerW, contentBottom), true);
        if (activeTab_ >= 0 && activeTab_ < static_cast<int>(model_.tabs.size())) {
            drawItems(dl, ImVec2(innerX, contentTop), innerW, model_.tabs[activeTab_],
                      scroll_, contentTop, contentBottom, dt);
        }
        dl->PopClipRect();

        // Scrollbar
        if (contentH > viewH && viewH > 0.0f) {
            const float barH = std::max(30.0f * s, viewH * viewH / contentH);
            const float t = scroll_ / std::max(1.0f, contentH - viewH);
            const float by = contentTop + t * (viewH - barH);
            dl->AddRectFilled(ImVec2(pMax.x - pad + 2.0f * s, by),
                              ImVec2(pMax.x - pad + 5.0f * s, by + barH),
                              IM_COL32(160, 220, 255, 150), 1.5f * s);
        }

        drawFooter(dl, ImVec2(innerX, pMax.y - pad - footerH), innerW, footerH);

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
        if (panelInteractive && canScroll && mouseDown && !sliderActive_ && pressStart_.x >= innerX &&
            pressStart_.x <= innerX + innerW && pressStart_.y >= contentTop &&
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
            const float grip = 34.0f * s;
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
