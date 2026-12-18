// esp.h — builds one ESP frame from a world snapshot.
#pragma once

#include "entity.h"
#include "wwh_bridge.h"

namespace wwh {

void BuildEspFrame(const WorldSnapshot& ws, EspFrame* frame);

} // namespace wwh
