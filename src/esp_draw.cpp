#include "esp_draw.h"

#include <algorithm>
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
             const State& st, bool bridgeConnected) {
    if (!dl) return;
    if (!Flag(st, "ESP::ENABLE", false)) return;

    ImFont* font = ImGui::GetFont();
    const float fs = 15.0f;
    const float W = width;
    const float H = height;

    if (!bridgeConnected) {
        dl->AddText(font, 14.0f, ImVec2(16.0f, 56.0f), IM_COL32(255, 255, 255, 140),
                    "WWH bridge offline");
        return;
    }

    const bool drawBox = Flag(st, "ESP::BOX", true);
    const bool drawLine = Flag(st, "ESP::LINE", false);
    const bool drawName = Flag(st, "ESP::NAME", true);
    const bool drawHealth = Flag(st, "ESP::HEALTH", true);
    const bool drawDist = Flag(st, "ESP::DISTANCE", false);
    const float maxDist = static_cast<float>(Val(st, "ESP::MAX_DIST", 250));

    const ImU32 colBox = IM_COL32(255, 255, 255, 235);
    const ImU32 colShadow = IM_COL32(0, 0, 0, 170);
    const ImU32 colLine = IM_COL32(0, 229, 255, 150);
    const ImU32 colText = IM_COL32(255, 255, 255, 240);

    for (const auto& e : entries) {
        if (e.flags & 1u) continue; // local player flag
        if (maxDist > 0.0f && e.dist > maxDist) continue;
        if (!(e.w == e.w) || !(e.h == e.h)) continue;

        const float x = e.x * W;
        const float y = e.y * H;
        const float bw = e.w * W;
        const float bh = e.h * H;
        if (bw < 2.0f || bh < 2.0f) continue;
        if (x > W + 40.0f || x + bw < -40.0f || y > H + 40.0f || y + bh < -40.0f) continue;

        const float cx = x + bw * 0.5f;
        const float bottom = y + bh;

        if (drawLine) {
            dl->AddLine(ImVec2(W * 0.5f, H), ImVec2(cx, bottom), colLine, 1.5f);
        }

        if (drawBox) {
            dl->AddRect(ImVec2(x - 1.0f, y - 1.0f), ImVec2(x + bw + 1.0f, bottom + 1.0f),
                        colShadow, 0.0f, 0, 3.0f);
            dl->AddRect(ImVec2(x, y), ImVec2(x + bw, bottom), colBox, 0.0f, 0, 1.4f);

            const float corner = std::min(bw, bh) * 0.24f;
            const float t = 2.6f;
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
            const float barW = 5.0f;
            const float bx = x - barW - 4.0f;
            dl->AddRectFilled(ImVec2(bx, y), ImVec2(bx + barW, bottom), IM_COL32(0, 0, 0, 150));
            dl->AddRectFilled(ImVec2(bx, bottom - bh * hp), ImVec2(bx + barW, bottom),
                              IM_COL32(0, 255, 102, 230));
            dl->AddRect(ImVec2(bx, y), ImVec2(bx + barW, bottom), IM_COL32(0, 0, 0, 180), 0.0f, 0, 1.0f);
        }

        if (drawName && e.name[0] != '\0') {
            char nbuf[32];
            std::snprintf(nbuf, sizeof(nbuf), "%.24s", e.name);
            const ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, nbuf);
            dl->AddText(font, fs, ImVec2(cx - ts.x * 0.5f, y - ts.y - 4.0f), colText, nbuf);
        }

        if (drawDist) {
            char dbuf[24];
            std::snprintf(dbuf, sizeof(dbuf), "%dm", static_cast<int>(e.dist + 0.5f));
            const ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, dbuf);
            dl->AddText(font, fs, ImVec2(cx - ts.x * 0.5f, bottom + 3.0f), colText, dbuf);
        }
    }
}

} // namespace lm
