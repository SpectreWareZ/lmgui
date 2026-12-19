#include "esp_draw.h"
#include "lm_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace lm {

namespace {

int Val(const State& st, const char* key, int def) {
    auto it = st.values.find(key);
    return it == st.values.end() ? def : it->second;
}

bool Flag(const State& st, const char* key, bool def = false) {
    auto it = st.values.find(key);
    return it == st.values.end() ? def : it->second != 0;
}

} // namespace

void DrawEsp(ImDrawList* dl, float width, float height,
             const std::vector<wwh::EspEntry>& entries,
             const State& st, bool bridgeConnected,
             float gameFps, float fovYDeg) {
    if (!dl) return;

    const float fs = 15.0f;
    ImFont* font = UiFont(fs, true);
    if (!font) font = ImGui::GetFont();
    const float W = width;
    const float H = height;
    const ImU32 colText = IM_COL32(255, 255, 255, 255);
    const ImU32 colTextShadow = IM_COL32(0, 0, 0, 220);

    auto text = [&](float x, float y, float size, ImU32 col, const char* str) {
        ImFont* f = UiFont(size, true);
        if (!f) f = font;
        const float px = f->FontSize;
        const ImVec2 p(std::floor(x + 0.5f), std::floor(y + 0.5f));
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dy == 0) continue;
                dl->AddText(f, px, ImVec2(p.x + dx * 1.3f, p.y + dy * 1.3f), colTextShadow, str);
            }
        }
        dl->AddText(f, px, p, col, str);
    };

    // HUD draws even when ESP is switched off.
    const float maxDistHud = static_cast<float>(Val(st, "ESP::MAX_DIST", 250));
    float hy = 18.0f;
    if (Flag(st, "HUD::FPS", true)) {
        char buf[48];
        if (gameFps > 0.5f) std::snprintf(buf, sizeof(buf), "FPS %.0f", gameFps);
        else std::snprintf(buf, sizeof(buf), "FPS --");
        text(20.0f, hy, 17.0f, colText, buf);
        hy += 25.0f;
    }
    if (Flag(st, "HUD::ENEMIES", true)) {
        int enemies = 0;
        for (const auto& e : entries) {
            if (e.flags & 1u) continue;
            if (!(e.w > 0.0f) || !(e.h > 0.0f)) continue;
            if (maxDistHud > 0.0f && e.dist > maxDistHud) continue;
            ++enemies;
        }
        char buf[48];
        std::snprintf(buf, sizeof(buf), "ENEMIES %d", enemies);
        text(20.0f, hy, 17.0f, colText, buf);
        hy += 25.0f;
    }
    if (Flag(st, "HUD::WATERMARK", true)) {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "LM PRO v%s  ·  %s %s",
                      kLmVersion, kGameName, kGameVersion);
        const float wf = 14.0f;
        ImFont* wfont = UiFont(wf, true);
        if (!wfont) wfont = font;
        const ImVec2 ts = wfont->CalcTextSizeA(wfont->FontSize, FLT_MAX, 0.0f, buf);
        text(W - ts.x - 20.0f, H - 34.0f, wf, IM_COL32(255, 255, 255, 230), buf);
    }
    if (Flag(st, "HUD::CROSSHAIR", false)) {
        const float cx = W * 0.5f, cy = H * 0.5f;
        const float gap = 5.0f, len = 10.0f;
        const ImU32 crossCol = IM_COL32(255, 255, 255, 210);
        dl->AddLine(ImVec2(cx - gap - len, cy), ImVec2(cx - gap, cy), colTextShadow, 3.0f);
        dl->AddLine(ImVec2(cx + gap, cy), ImVec2(cx + gap + len, cy), colTextShadow, 3.0f);
        dl->AddLine(ImVec2(cx, cy - gap - len), ImVec2(cx, cy - gap), colTextShadow, 3.0f);
        dl->AddLine(ImVec2(cx, cy + gap), ImVec2(cx, cy + gap + len), colTextShadow, 3.0f);
        dl->AddLine(ImVec2(cx - gap - len, cy), ImVec2(cx - gap, cy), crossCol, 1.6f);
        dl->AddLine(ImVec2(cx + gap, cy), ImVec2(cx + gap + len, cy), crossCol, 1.6f);
        dl->AddLine(ImVec2(cx, cy - gap - len), ImVec2(cx, cy - gap), crossCol, 1.6f);
        dl->AddLine(ImVec2(cx, cy + gap), ImVec2(cx, cy + gap + len), crossCol, 1.6f);
        dl->AddCircleFilled(ImVec2(cx, cy), 1.4f, crossCol, 12);
    }

    if (Flag(st, "AIM::SHOW_FOV", true)) {
        const float aimFov = static_cast<float>(Val(st, "AIM::FOV", 90));
        const float vfov = (fovYDeg > 1.0f && fovYDeg < 179.0f) ? fovYDeg : 60.0f;
        const float halfRad = std::max(5.0f, aimFov) * 0.5f * 3.14159265f / 180.0f;
        const float vHalfRad = vfov * 0.5f * 3.14159265f / 180.0f;
        const float radius = (H * 0.5f) * std::tan(halfRad) / std::tan(vHalfRad);
        const float cx = W * 0.5f, cy = H * 0.5f;
        if (radius > 8.0f && radius < std::max(W, H) * 4.0f) {
            dl->AddCircle(ImVec2(cx, cy), radius, IM_COL32(0, 0, 0, 90), 96, 4.0f);
            dl->AddCircle(ImVec2(cx, cy), radius, UiThemeAccent(210), 96, 2.0f);
        }
    }

    if (!Flag(st, "ESP::ENABLE", false)) return;

    if (!bridgeConnected) {
        text(20.0f, hy + 4.0f, 15.0f, IM_COL32(255, 255, 255, 230), "WWH bridge offline");
        return;
    }

    const bool drawBox = Flag(st, "ESP::BOX", true);
    const bool drawLine = Flag(st, "ESP::LINE", false);
    const bool drawName = Flag(st, "ESP::NAME", true);
    const bool drawHealth = Flag(st, "ESP::HEALTH", true);
    const bool drawDist = Flag(st, "ESP::DISTANCE", true);
    const float maxDist = static_cast<float>(Val(st, "ESP::MAX_DIST", 250));

    const ImU32 colBox = IM_COL32(255, 255, 255, 245);
    const ImU32 colShadow = IM_COL32(0, 0, 0, 200);
    const ImU32 colFill = IM_COL32(255, 255, 255, 22);
    const ImU32 colLine = UiThemeAccent(170);

    // Projected boxes at 80-140 m came out 5x11 px on a 720p overlay: a
    // hairline nobody could find. Enforce a readable minimum pixel box,
    // keeping the projected centre-x and feet (bottom edge) anchored so the
    // box still sits on the soldier.
    constexpr float kMinBoxW = 22.0f;
    constexpr float kMinBoxH = 44.0f;

    for (const auto& e : entries) {
        if (e.flags & 1u) continue; // local player flag
        if (maxDist > 0.0f && e.dist > maxDist) continue;
        if (!(e.w == e.w) || !(e.h == e.h)) continue;

        float x = e.x * W;
        float y = e.y * H;
        float bw = e.w * W;
        float bh = e.h * H;
        if (!(bw > 0.0f) || !(bh > 0.0f)) continue;

        const float cx = x + bw * 0.5f;
        if (bw < kMinBoxW) {
            bw = kMinBoxW;
            x = cx - bw * 0.5f;
        }
        if (bh < kMinBoxH) {
            const float bottom0 = y + bh;
            bh = kMinBoxH;
            y = bottom0 - bh;
        }
        if (x < -kMinBoxW * 2.0f || x + bw > W + kMinBoxW * 2.0f ||
            y < -kMinBoxH * 2.0f || y + bh > H + kMinBoxH * 2.0f) {
            continue;
        }

        const float bottom = y + bh;

        if (drawLine) {
            dl->AddLine(ImVec2(W * 0.5f, H), ImVec2(cx, bottom), colLine, 2.0f);
        }

        if (drawBox) {
            dl->AddRectFilled(ImVec2(x, y), ImVec2(x + bw, bottom), colFill, 0.0f);
            dl->AddRect(ImVec2(x - 1.5f, y - 1.5f),
                        ImVec2(x + bw + 1.5f, bottom + 1.5f),
                        colShadow, 0.0f, 0, 4.0f);
            dl->AddRect(ImVec2(x, y), ImVec2(x + bw, bottom), colBox, 0.0f, 0, 2.0f);

            const float corner = std::min(bw, bh) * 0.30f;
            const float t = 3.4f;
            // top-left
            dl->AddLine(ImVec2(x, y), ImVec2(x + corner, y), colBox, t);
            dl->AddLine(ImVec2(x, y), ImVec2(x, y + corner), colBox, t);
            // top-right
            dl->AddLine(ImVec2(x + bw, y), ImVec2(x + bw - corner, y), colBox, t);
            dl->AddLine(ImVec2(x + bw, y), ImVec2(x + bw, y + corner), colBox, t);
            // bottom-left
            dl->AddLine(ImVec2(x, bottom), ImVec2(x + corner, bottom), colBox, t);
            dl->AddLine(ImVec2(x, bottom), ImVec2(x, bottom - corner), colBox, t);
            // bottom-right
            dl->AddLine(ImVec2(x + bw, bottom), ImVec2(x + bw - corner, bottom), colBox, t);
            dl->AddLine(ImVec2(x + bw, bottom), ImVec2(x + bw, bottom - corner), colBox, t);
        }

        if (drawHealth && e.hp >= 0.0f) {
            const float hp = std::clamp(e.hp, 0.0f, 1.0f);
            const float barW = 6.0f;
            const float bx = x - barW - 4.0f;
            dl->AddRectFilled(ImVec2(bx, y), ImVec2(bx + barW, bottom), IM_COL32(0, 0, 0, 160));
            dl->AddRectFilled(ImVec2(bx, bottom - bh * hp), ImVec2(bx + barW, bottom),
                              IM_COL32(0, 255, 102, 235));
            dl->AddRect(ImVec2(bx, y), ImVec2(bx + barW, bottom), IM_COL32(0, 0, 0, 200), 0.0f, 0, 1.0f);
        }

        if (drawName && e.name[0] != '\0') {
            char nbuf[32];
            std::snprintf(nbuf, sizeof(nbuf), "%.24s", e.name);
            const ImVec2 ts = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, nbuf);
            dl->AddText(font, font->FontSize, ImVec2(cx - ts.x * 0.5f + 1.0f, y - ts.y - 3.0f),
                        colTextShadow, nbuf);
            dl->AddText(font, font->FontSize, ImVec2(cx - ts.x * 0.5f, y - ts.y - 4.0f), colText, nbuf);
        }

        if (drawDist) {
            char dbuf[24];
            std::snprintf(dbuf, sizeof(dbuf), "%dm", static_cast<int>(e.dist + 0.5f));
            const ImVec2 ts = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, dbuf);
            dl->AddText(font, font->FontSize, ImVec2(cx - ts.x * 0.5f + 1.0f, bottom + 4.0f),
                        colTextShadow, dbuf);
            dl->AddText(font, font->FontSize, ImVec2(cx - ts.x * 0.5f, bottom + 3.0f), colText, dbuf);
        }
    }
}

} // namespace lm
