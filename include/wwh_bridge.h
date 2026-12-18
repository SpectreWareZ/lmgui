// wwh_bridge.h — shared wire format between the in-game Zygisk module
// (com.gamedevltd.wwh) and the LMGUI overlay app.
//
// Socket: abstract unix socket WWH_SOCKET_NAME (no filesystem path, no
// SELinux file context). The module binds + listens, the overlay connects.
// Frames go module -> overlay; config packets go overlay -> module.
#pragma once

#include <stdint.h>

#define WWH_SOCKET_NAME "\0wwhmod"
#define WWH_SOCKET_NAME_LEN 7

namespace wwh {

constexpr uint32_t kEspMagic = 0x46485757; // 'WWHF' little-endian
constexpr uint32_t kCfgMagic = 0x47464357; // 'WCFG' little-endian
constexpr int kMaxEsp = 64;

struct __attribute__((packed)) EspEntry {
    float x;        // normalized screen rect, origin top-left
    float y;
    float w;
    float h;
    float hp;       // 0..1, -1 = unknown
    float dist;     // metres from camera
    int32_t team;   // 0 unknown, 1 = TeamA, 2 = TeamB
    uint32_t flags; // bit0 = local player
    char name[24];  // UTF-8, may be empty
};

struct __attribute__((packed)) EspFrame {
    uint32_t magic;
    uint32_t seq;
    uint32_t count;
    // Packed live info (same 32 bits, no wire-size change):
    //   high 16 bits = rendered FPS * 64  (0 = unavailable)
    //   low  16 bits = vertical FOV degrees * 100 (0 = unavailable)
    uint32_t pad;
    EspEntry entries[kMaxEsp];
};

inline uint32_t PackFrameInfo(float fps, float fovY) {
    const int fq = fps > 0.5f ? (fps < 1000.0f ? static_cast<int>(fps * 64.0f + 0.5f) : 65535) : 0;
    const int vq = fovY > 1.0f ? (fovY < 179.0f ? static_cast<int>(fovY * 100.0f + 0.5f) : 17900) : 0;
    return (static_cast<uint32_t>(fq & 0xffff) << 16) | static_cast<uint32_t>(vq & 0xffff);
}
inline float UnpackFrameFps(uint32_t pad) {
    return static_cast<float>((pad >> 16) & 0xffffu) / 64.0f;
}
inline float UnpackFrameFov(uint32_t pad) {
    return static_cast<float>(pad & 0xffffu) / 100.0f;
}

struct __attribute__((packed)) ModConfig {
    uint32_t magic;
    uint32_t seq;
    uint8_t aimEnable; // 0/1
    uint8_t aimTarget; // 0 = head, 1 = chest
    uint8_t aimVisible;// reserved
    uint8_t pad0;
    int32_t aimFov;    // half-angle limit is fov/2 degrees
    int32_t aimSmooth; // 1..20 (1 = instant)
    uint16_t aimMaxDist; // metres, 0 = unlimited
    uint8_t pad[10];
};

static_assert(sizeof(EspEntry) == 56, "EspEntry size");
static_assert(sizeof(EspFrame) == 16 + 56 * 64, "EspFrame size");
static_assert(sizeof(ModConfig) == 32, "ModConfig size");

} // namespace wwh
