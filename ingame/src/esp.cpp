// esp.cpp — camera projection + ESP frame assembly (pure math).
#include "wwh_bridge.h"
#include "entity.h"

#include <math.h>
#include <string.h>

namespace wwh {

namespace {

constexpr float kPi = 3.14159265358979323846f;

Vec3 Rotate(const Quat& q, const Vec3& v) {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    const float vx = v.x, vy = v.y, vz = v.z;
    // t = 2 * cross(q.xyz, v)
    const float tx = 2.0f * (y * vz - z * vy);
    const float ty = 2.0f * (z * vx - x * vz);
    const float tz = 2.0f * (x * vy - y * vx);
    // v' = v + w * t + cross(q.xyz, t)
    return Vec3{
        vx + w * tx + (y * tz - z * ty),
        vy + w * ty + (z * tx - x * tz),
        vz + w * tz + (x * ty - y * tx),
    };
}

struct View {
    Vec3 pos;
    Vec3 right, up, fwd;
    float tanX, tanY;
};

void MakeView(const WorldSnapshot& ws, View* v) {
    v->pos = ws.camPos;
    v->right = Rotate(ws.camRot, Vec3{1, 0, 0});
    v->up = Rotate(ws.camRot, Vec3{0, 1, 0});
    v->fwd = Rotate(ws.camRot, Vec3{0, 0, 1});
    const float tanY = tanf(ws.fovYDeg * 0.5f * kPi / 180.0f);
    v->tanY = tanY > 1e-4f ? tanY : 0.577f;
    v->tanX = v->tanY * ws.aspect;
}

bool Project(const View& v, const Vec3& world, float* sx, float* sy, float* depth) {
    const float dx = world.x - v.pos.x;
    const float dy = world.y - v.pos.y;
    const float dz = world.z - v.pos.z;
    const float x = dx * v.right.x + dy * v.right.y + dz * v.right.z;
    const float y = dx * v.up.x + dy * v.up.y + dz * v.up.z;
    const float z = dx * v.fwd.x + dy * v.fwd.y + dz * v.fwd.z;
    if (z <= 0.05f) return false;
    const float ndcX = x / (z * v.tanX);
    const float ndcY = y / (z * v.tanY);
    *sx = 0.5f + 0.5f * ndcX;
    *sy = 0.5f - 0.5f * ndcY;
    *depth = z;
    return true;
}

} // namespace

void BuildEspFrame(const WorldSnapshot& ws, EspFrame* frame) {
    frame->magic = kEspMagic;
    frame->pad = 0;
    uint32_t n = 0;
    if (!ws.camera || !ws.camTransform) {
        frame->count = 0;
        return;
    }
    View view;
    MakeView(ws, &view);

    for (int i = 0; i < ws.count && n < static_cast<uint32_t>(kMaxEsp); ++i) {
        const Vec3 feet = ws.ents[i].pos;
        const Vec3 head{feet.x, feet.y + off::kStandHeight, feet.z};
        float fx, fy, fz, hx, hy, hz;
        if (!Project(view, feet, &fx, &fy, &fz)) continue;
        if (!Project(view, head, &hx, &hy, &hz)) continue;

        const float hNorm = fy - hy;
        if (!(hNorm > 0.002f) || hNorm > 3.0f) continue;

        const float wNorm = hNorm * off::kBoxWidthRatio / ws.aspect;
        const float cx = (fx + hx) * 0.5f;
        const float x = cx - wNorm * 0.5f;
        const float y = hy;

        if (x > 1.2f || x + wNorm < -0.2f || y > 1.2f || y + hNorm < -0.2f) continue;
        if (!(x == x) || !(y == y) || !(wNorm == wNorm)) continue;

        EspEntry& e = frame->entries[n];
        memset(&e, 0, sizeof(e));
        e.x = x;
        e.y = y;
        e.w = wNorm;
        e.h = hNorm;
        e.hp = -1.0f;
        e.dist = ws.ents[i].dist;
        e.team = 0;
        e.flags = 0;
        memset(e.name, 0, sizeof(e.name));
        ++n;
    }
    frame->count = n;
}

} // namespace wwh
