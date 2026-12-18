// aim.h — aimbot tick driven by the overlay's ModConfig.
#pragma once

#include "entity.h"
#include "wwh_bridge.h"

namespace wwh {

// Runs one aimbot step on the current world snapshot. Call from the worker
// thread at ~120 Hz. dt in seconds.
void AimTick(const WorldSnapshot& ws, const ModConfig& cfg, float dt);

} // namespace wwh
