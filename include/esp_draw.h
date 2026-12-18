// esp_draw.h — screens-space ESP rendering on the overlay's ImGui drawlist.
#pragma once

#include <imgui.h>
#include <vector>

#include "lm_core.h"
#include "wwh_bridge.h"

namespace lm {

void DrawEsp(ImDrawList* dl, float width, float height,
             const std::vector<wwh::EspEntry>& entries,
             const State& st, bool bridgeConnected,
             float gameFps, float fovYDeg);

} // namespace lm
