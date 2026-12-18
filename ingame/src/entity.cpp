#include "entity.h"
#include "diag.h"

#include <math.h>
#include <time.h>
#include <stdint.h>
#include <string.h>

namespace wwh {

namespace {

void* g_players[kMaxEsp];
int g_playerCount = 0;
bool g_localOk = false;

struct ScanCtx {
    int count;
};
struct CamCtx {
    int count;
    void* cam;
};
struct FpcCtx {
    int count;
    void* fpc;
};
int g_heapVisited = 0;      // objects seen in the last heap walk
int g_heapClassMatch = 0;   // objects whose klass matched the target
void* g_heapFirstKlass[4] = {nullptr, nullptr, nullptr, nullptr};

ScanCtx* g_activeScan = nullptr;
CamCtx* g_activeCamScan = nullptr;
FpcCtx* g_activeFpcScan = nullptr;
void* g_cachedFpc = nullptr;
void* g_cachedCam = nullptr;
void* g_lastLocal = nullptr;
double g_lastFpcScanMs = 0.0;
double g_lastCamScanMs = 0.0;

// The callback argument order in this il2cpp build is not reliable
// (userData first, object second); match by pointer identity so either order
// works.
void HeapCb(void* a, void* b) {
    ScanCtx* ctx = nullptr;
    void* obj = nullptr;
    CamCtx* camCtx = nullptr;
    if (a == g_activeScan) { ctx = static_cast<ScanCtx*>(a); obj = b; }
    else if (b == g_activeScan) { ctx = static_cast<ScanCtx*>(b); obj = a; }
    else if (a == g_activeCamScan) { camCtx = static_cast<CamCtx*>(a); obj = b; }
    else if (b == g_activeCamScan) { camCtx = static_cast<CamCtx*>(b); obj = a; }
    else if (a == g_activeFpcScan) {
        FpcCtx* f = static_cast<FpcCtx*>(a);
        if (b) {
            const uintptr_t fa = reinterpret_cast<uintptr_t>(b);
            if (fa >= 0x1000 && !(fa & 7) && *reinterpret_cast<void**>(b) == g_klassFpc && !f->fpc) {
                f->fpc = b;
            }
        }
        f->count++;
        return;
    } else return;
    if (camCtx) {
        if (!obj) return;
        const uintptr_t caddr = reinterpret_cast<uintptr_t>(obj);
        if (caddr < 0x1000 || (caddr & 7)) return;
        if (*reinterpret_cast<void**>(obj) != g_klassCamera) return;
        if (!camCtx->cam) camCtx->cam = obj;
        camCtx->count++;
        return;
    }
    if (!obj) return;
    ++g_heapVisited;
    const uintptr_t addr = reinterpret_cast<uintptr_t>(obj);
    if (addr < 0x1000 || (addr & 7)) return;
    // Il2CppObject::klass sits at offset 0.
    void* klass = *reinterpret_cast<void**>(obj);
    if (klass == g_klassNetworkPlayer) {
        ++g_heapClassMatch;
        if (ctx->count < kMaxEsp) g_players[ctx->count++] = obj;
        return;
    }
    for (int i = 0; i < 4; ++i) {
        if (g_heapFirstKlass[i] == nullptr) { g_heapFirstKlass[i] = klass; break; }
    }
}

double NowMsE() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

inline bool ValidUnityObj(void* obj) {
    if (!obj) return false;
    const uintptr_t a = reinterpret_cast<uintptr_t>(obj);
    if ((a & 7) != 0 || a < 0x1000) return false;
    return *reinterpret_cast<void**>(static_cast<uint8_t*>(obj) + 0x10) != nullptr;
}

inline bool Finite(float v) {
    return v == v && v > -1.0e6f && v < 1.0e6f;
}

inline bool ValidVec(const Vec3& v) {
    return Finite(v.x) && Finite(v.y) && Finite(v.z);
}

inline float Dist3(const Vec3& a, const Vec3& b) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

} // namespace

// List<NetworkPlayer> holder (TypeDefIndex 3584): field +0x20 is the list.
// .NET List<T>: items array +0x10, size +0x18, array data +0x20.
struct ListCtx {
    int count;
    void* holder;
    void* list;
};
ListCtx* g_activeListScan = nullptr;

void* FindPlayerListHolder() {
    if (!g_klassPlayerList || !g_il2.gc_foreach_heap) return nullptr;
    ListCtx ctx{0, nullptr, nullptr};
    struct Scan {
        static void Cb(void* a, void* b) {
            ListCtx* c = nullptr;
            void* obj = nullptr;
            if (a == g_activeListScan) { c = static_cast<ListCtx*>(a); obj = b; }
            else if (b == g_activeListScan) { c = static_cast<ListCtx*>(b); obj = a; }
            else return;
            if (!obj) return;
            const uintptr_t addr = reinterpret_cast<uintptr_t>(obj);
            if (addr < 0x1000 || (addr & 7)) return;
            if (*reinterpret_cast<void**>(obj) != g_klassPlayerList) return;
            c->count++;
            if (!c->holder) c->holder = obj;
        }
    };
    g_activeListScan = &ctx;
    g_il2.gc_foreach_heap(&Scan::Cb, &ctx);
    g_activeListScan = nullptr;
    static int listLog = 0;
    if (listLog++ < 5) wwh_log("playerlist: instances=%d first=%p", ctx.count, ctx.holder);
    if (!ctx.holder) return nullptr;
    void* list = *reinterpret_cast<void**>(static_cast<uint8_t*>(ctx.holder) + 0x20);
    return list;
}

int SnapshotFromList(WorldSnapshot* out) {
    void* list = FindPlayerListHolder();
    if (!list) return 0;
    void* items = *reinterpret_cast<void**>(static_cast<uint8_t*>(list) + 0x10);
    const int size = *reinterpret_cast<int*>(static_cast<uint8_t*>(list) + 0x18);
    if (!items || size <= 0 || size > 512) return 0;
    void** data = reinterpret_cast<void**>(static_cast<uint8_t*>(items) + 0x20);
    int count = 0;
    for (int i = 0; i < size && count < kMaxEsp; ++i) {
        void* p = data[i];
        if (!p || p == out->localPlayer) continue;
        void* transform = *reinterpret_cast<void**>(static_cast<uint8_t*>(p) + off::kPlayerTransform);
        if (!ValidTransform(transform)) continue;
        Vec3 pos = TransformGetPos(transform);
        if (!ValidVec(pos)) continue;
        out->ents[count].player = p;
        out->ents[count].pos = pos;
        out->ents[count].dist = Dist3(pos, out->camPos);
        ++count;
    }
    static int listUse = 0;
    if (listUse++ < 5) wwh_log("playerlist: size=%d kept=%d", size, count);
    return count;
}

void* FindFpcByHeap() {
    if (!g_klassFpc || !g_il2.gc_foreach_heap) return nullptr;
    FpcCtx ctx{0, nullptr};
    g_activeFpcScan = &ctx;
    g_il2.gc_foreach_heap(HeapCb, &ctx);
    g_activeFpcScan = nullptr;
    static int fpcLog = 0;
    if (fpcLog++ < 5) wwh_log("fpc heap: found=%d first=%p", ctx.count, ctx.fpc);
    return ctx.fpc;
}

void* LocalPlayerFromFpc(void* fpc) {
    if (!fpc) return nullptr;
    // FirstPersonController._networkPlayer (reactive wrapper): value at +0x8.
    void* wrapper = *reinterpret_cast<void**>(static_cast<uint8_t*>(fpc) + 0x148);
    if (!wrapper) return nullptr;
    void* player = *reinterpret_cast<void**>(static_cast<uint8_t*>(wrapper) + 0x8);
    return player;
}

void* GetLocalPlayer() {
    if (!g_klassLocalHolder) return nullptr;
    ClassInit(g_klassLocalHolder);
    void* p = ReadStaticPtr(g_klassLocalHolder, off::kLocalHolderNetworkPlayer);
    static int lpLog = 0;
    if (lpLog++ < 5) wwh_log("local: static data=%p player=%p", GetStaticFieldData(g_klassLocalHolder), p);
    if (!p) return nullptr;
    // Validate it is still a live NetworkPlayer (klass at offset 0).
    if (g_il2.object_get_class) {
        void* k = g_il2.object_get_class(p);
        if (k && k != g_klassNetworkPlayer) return nullptr;
    }
    return p;
}

bool ValidTransform(void* transform) {
    if (!transform) return false;
    const uintptr_t a = reinterpret_cast<uintptr_t>(transform);
    if (a & 7) return false;
    void* klass = *reinterpret_cast<void**>(transform);
    if (!klass || (reinterpret_cast<uintptr_t>(klass) & 7)) return false;
    // UnityEngine.Object::m_CachedPtr is at 0x10; null means destroyed.
    return *reinterpret_cast<void**>(static_cast<uint8_t*>(transform) + 0x10) != nullptr;
}

void* GetLocalFpc() {
    if (!g_klassLocalHolder) return nullptr;
    return ReadStaticPtr(g_klassLocalHolder, off::kLocalHolderFpc);
}

void RefreshPlayerList() {
    if (!g_klassNetworkPlayer) return;
    g_playerCount = 0;
    static int scans = 0;
    ++scans;
    if (!g_il2.gc_foreach_heap) {
        wwh_log("refresh: gc_foreach_heap missing");
        return;
    }
    ScanCtx ctx{0};
    g_activeScan = &ctx;
    g_il2.gc_foreach_heap(HeapCb, &ctx);
    g_activeScan = nullptr;
    g_playerCount = ctx.count;
    static int lastMatched = -1, lastKept = -1;
    if (scans <= 3 || g_heapClassMatch != lastMatched || g_playerCount != lastKept) {
        wwh_log("refresh scan=%d visited=%d matched=%d kept=%d target=%p",
                scans, g_heapVisited, g_heapClassMatch, g_playerCount, g_klassNetworkPlayer);
        lastMatched = g_heapClassMatch;
        lastKept = g_playerCount;
    }
    g_heapVisited = 0;
    g_heapClassMatch = 0;
    for (int i = 0; i < 4; ++i) g_heapFirstKlass[i] = nullptr;
}

void* FindCameraByHeap() {
    if (!g_klassCamera || !g_il2.gc_foreach_heap) return nullptr;
    CamCtx ctx{0, nullptr};
    g_activeCamScan = &ctx;
    g_il2.gc_foreach_heap(HeapCb, &ctx);
    g_activeCamScan = nullptr;
    static int camLog = 0;
    if (camLog++ < 5) wwh_log("camera heap: found=%d first=%p", ctx.count, ctx.cam);
    return ctx.cam;
}

bool BuildWorldSnapshot(WorldSnapshot* out) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    const double nowMs = NowMsE();

    static int snapLog = 0;
    const bool verbose = snapLog++ < 5;

    void* local = GetLocalPlayer();
    void* fpc = GetLocalFpc();
    if (!fpc && g_cachedFpc && ValidUnityObj(g_cachedFpc)) fpc = g_cachedFpc;
    if (!fpc && (nowMs - g_lastFpcScanMs) >= 400.0) {
        g_lastFpcScanMs = nowMs;
        fpc = FindFpcByHeap();
        if (fpc) g_cachedFpc = fpc;
    }
    if (fpc) g_cachedFpc = fpc;
    if (!local && fpc) local = LocalPlayerFromFpc(fpc);
    if (local) g_lastLocal = local;

    // Resolve the actual NetworkPlayer class from the live local object. If the
    // class pointer differs from the metadata lookup (assembly reload / wrong
    // image), adopt the live one so the heap scan matches.
    if (local) {
        void* lk = *reinterpret_cast<void**>(local);
        if (lk && g_klassNetworkPlayer && lk != g_klassNetworkPlayer) {
            static int adoptLog = 0;
            if (adoptLog++ == 0) {
                char nm[64] = {0};
                SafeClassName(lk, nm, sizeof(nm));
                wwh_log("local klass=%p target=%p name=%s", lk, g_klassNetworkPlayer, nm);
                if (nm[0] != '\0' && strstr(nm, "NetworkPlayer")) {
                    g_klassNetworkPlayer = lk;
                    wwh_log("adopted live NetworkPlayer class=%p", lk);
                }
            }
        }
    }

    out->localPlayer = local;
    out->localFpc = fpc;
    if (verbose) wwh_log("snap: local=%p fpc=%p", local, fpc);

    // Camera: cached field first, then throttled heap scan, then get_main.
    void* camera = nullptr;
    if (fpc) camera = *reinterpret_cast<void**>(static_cast<uint8_t*>(fpc) + off::kFpcCamera);
    if (!camera && g_cachedCam && ValidUnityObj(g_cachedCam)) camera = g_cachedCam;
    if (!camera && (nowMs - g_lastCamScanMs) >= 400.0) {
        g_lastCamScanMs = nowMs;
        camera = FindCameraByHeap();
        if (camera) g_cachedCam = camera;
    }
    if (camera) g_cachedCam = camera;
    if (!camera) camera = CameraGetMain();
    if (verbose) wwh_log("snap: camera=%p", camera);
    if (!camera) return false;
    void* camTransform = ComponentGetTransform(camera);
    if (verbose) wwh_log("snap: camTransform=%p", camTransform);
    if (!camTransform) return false;
    out->camera = camera;
    out->camTransform = camTransform;
    out->camPos = TransformGetPos(camTransform);
    if (verbose) wwh_log("snap: camPos %.2f %.2f %.2f", out->camPos.x, out->camPos.y, out->camPos.z);
    out->camRot = TransformGetRot(camTransform);
    if (verbose) wwh_log("snap: camRot %.2f %.2f %.2f %.2f", out->camRot.x, out->camRot.y, out->camRot.z, out->camRot.w);
    if (!ValidVec(out->camPos)) return false;

    float fov = CameraGetFov(camera);
    if (!(fov > 20.0f && fov < 140.0f)) fov = 60.0f;
    float aspect = CameraGetAspect(camera);
    if (!(aspect > 0.2f && aspect < 4.0f)) aspect = 16.0f / 9.0f;
    out->fovYDeg = fov;
    out->aspect = aspect;

    // The List<NetworkPlayer> holder class is not instantiated in this build
    // (heap scan showed 0 instances), so player discovery uses the throttled
    // NetworkPlayer heap scan from RefreshPlayerList only.
    int count = 0;
    int skLocal = 0, skNull = 0, skTr = 0, skPos = 0;
    for (int i = 0; i < g_playerCount && count < kMaxEsp; ++i) {
        void* p = g_players[i];
        if (!p) { ++skNull; continue; }
        if (p == local) { ++skLocal; continue; }
        void* transform = *reinterpret_cast<void**>(static_cast<uint8_t*>(p) + off::kPlayerTransform);
        if (!ValidTransform(transform)) { ++skTr; continue; }
        Vec3 pos = TransformGetPos(transform);
        if (!ValidVec(pos)) { ++skPos; continue; }
        if (verbose && count < 3) wwh_log("snap: ent pos %.2f %.2f %.2f", pos.x, pos.y, pos.z);
        out->ents[count].player = p;
        out->ents[count].pos = pos;
        out->ents[count].dist = Dist3(pos, out->camPos);
        ++count;
    }
    if (g_playerCount > 0 && (verbose || count > 0)) {
        static int lastOut = -1;
        if (count != lastOut) {
            wwh_log("world: players=%d out=%d skipLocal=%d skipNull=%d skipTr=%d skipPos=%d local=%p",
                    g_playerCount, count, skLocal, skNull, skTr, skPos, local);
            lastOut = count;
        }
    }
    out->count = count;
    return true;
}

} // namespace wwh
