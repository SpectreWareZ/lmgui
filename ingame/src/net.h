// net.h — abstract-socket bridge between the in-game module and LMGUI.
#pragma once

#include "wwh_bridge.h"

namespace wwh {

// Starts the listener. Returns false if the abstract socket is already bound.
bool NetServe();

// Sends one ESP frame to the connected overlay (no-op without a client).
void NetSendFrame(const EspFrame& frame);

// Latest config received from the overlay.
void GetConfig(ModConfig* out);

} // namespace wwh
