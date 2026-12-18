// entity.h — local player + live NetworkPlayer discovery and transforms.
#pragma once

#include "il2cpp_api.h"
#include "wwh_bridge.h"

namespace wwh {

struct EntRef {
    void* player;
    Vec3 pos;
    float dist;
};

struct WorldSnapshot {
    void* localPlayer;
    void* localFpc;
    void* camera;
    void* camTransform;
    Vec3 camPos;
    Quat camRot;
    float fovYDeg;
    float aspect;
    int count;
    EntRef ents[kMaxEsp];
};

// Reads the local player pointer (cheap; safe to call every tick).
void* GetLocalPlayer();
void* GetLocalFpc();

// Cheap guard before calling Unity Transform methods on a managed pointer.
bool ValidTransform(void* transform);
void* FindFpcByHeap();
void* LocalPlayerFromFpc(void* fpc);

// Refreshes the player object list from the il2cpp GC heap. Call every ~500 ms.
void RefreshPlayerList();

// Per-frame snapshot: local refs, camera, and world positions of all enemies.
bool BuildWorldSnapshot(WorldSnapshot* out);

// Gameplay offsets (from dump.cs of WWH 1.58.0, TypeDefIndex in comments).
namespace off {
constexpr size_t kLocalHolderNetworkPlayer = 0x18; // static field
constexpr size_t kLocalHolderFpc = 0x20;           // static field
constexpr size_t kPlayerTransform = 0xB8;          // NetworkPlayer.<Transform>k__BackingField
constexpr size_t kFpcRotatePoint = 0x20;           // FirstPersonController._rotatePoint
constexpr size_t kFpcPlayerCam = 0xC0;             // public Transform PlayerCam
constexpr size_t kFpcCamera = 0xE0;                // public Camera FPSCamera
constexpr size_t kFpcPlayerWrapper = 0x148;        // wrapper<NetworkPlayer>
constexpr size_t kWrapperValue = 0x8;              // wrapper.value
constexpr float kStandHeight = 1.80f;              // metres (head)
constexpr float kHeadHeight = 1.58f;
constexpr float kChestHeight = 1.15f;
constexpr float kBoxWidthRatio = 0.45f;            // pixel width / pixel height
} // namespace off

} // namespace wwh
