#include "aim.h"

#include <math.h>

namespace wwh {

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDeg2Rad = kPi / 180.0f;

Vec3 Normalize(const Vec3& v) {
    const float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len < 1e-6f) return Vec3{0, 0, 1};
    return Vec3{v.x / len, v.y / len, v.z / len};
}

float Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Cross(const Vec3& a, const Vec3& b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 Rotate(const Quat& q, const Vec3& v) {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    const float vx = v.x, vy = v.y, vz = v.z;
    const float tx = 2.0f * (y * vz - z * vy);
    const float ty = 2.0f * (z * vx - x * vz);
    const float tz = 2.0f * (x * vy - y * vx);
    return Vec3{
        vx + w * tx + (y * tz - z * ty),
        vy + w * ty + (z * tx - x * tz),
        vz + w * tz + (x * ty - y * tx),
    };
}

// Unity-style Quaternion.LookRotation(forward, Vector3.up).
Quat LookRotation(const Vec3& forward) {
    const Vec3 f = Normalize(forward);
    const Vec3 up{0, 1, 0};
    Vec3 r = Cross(up, f);
    if (Dot(r, r) < 1e-8f) {
        // forward parallel to world up: pick an arbitrary right vector
        r = Vec3{1, 0, 0};
    }
    r = Normalize(r);
    const Vec3 u = Cross(f, r);

    const float m00 = r.x, m01 = u.x, m02 = f.x;
    const float m10 = r.y, m11 = u.y, m12 = f.y;
    const float m20 = r.z, m21 = u.z, m22 = f.z;

    const float trace = m00 + m11 + m22;
    Quat q{};
    if (trace > 0.0f) {
        const float s = sqrtf(trace + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (m21 - m12) / s;
        q.y = (m02 - m20) / s;
        q.z = (m10 - m01) / s;
    } else if (m00 > m11 && m00 > m22) {
        const float s = sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
        q.w = (m21 - m12) / s;
        q.x = 0.25f * s;
        q.y = (m01 + m10) / s;
        q.z = (m02 + m20) / s;
    } else if (m11 > m22) {
        const float s = sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
        q.w = (m02 - m20) / s;
        q.x = (m01 + m10) / s;
        q.y = 0.25f * s;
        q.z = (m12 + m21) / s;
    } else {
        const float s = sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
        q.w = (m10 - m01) / s;
        q.x = (m02 + m20) / s;
        q.y = (m12 + m21) / s;
        q.z = 0.25f * s;
    }
    const float len = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len > 1e-6f) {
        q.x /= len; q.y /= len; q.z /= len; q.w /= len;
    }
    return q;
}

Quat Slerp(const Quat& a, const Quat& bIn, float t) {
    Quat b = bIn;
    float cosHalf = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (cosHalf < 0.0f) {
        b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w;
        cosHalf = -cosHalf;
    }
    if (cosHalf > 0.9995f) {
        Quat r{
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t,
            a.z + (b.z - a.z) * t,
            a.w + (b.w - a.w) * t,
        };
        const float len = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
        if (len > 1e-6f) { r.x /= len; r.y /= len; r.z /= len; r.w /= len; }
        return r;
    }
    const float half = acosf(cosHalf > 1.0f ? 1.0f : cosHalf);
    const float sinHalf = sqrtf(1.0f - cosHalf * cosHalf);
    const float wa = sinf((1.0f - t) * half) / sinHalf;
    const float wb = sinf(t * half) / sinHalf;
    return Quat{
        a.x * wa + b.x * wb,
        a.y * wa + b.y * wb,
        a.z * wa + b.z * wb,
        a.w * wa + b.w * wb,
    };
}

} // namespace

void AimTick(const WorldSnapshot& ws, const ModConfig& cfg, float dt) {
    if (!cfg.aimEnable) return;
    if (!ws.camTransform || !ws.camera) return;

    const int fov = cfg.aimFov < 5 ? 5 : (cfg.aimFov > 180 ? 180 : cfg.aimFov);
    const float maxAngleCos = cosf((fov * 0.5f) * kDeg2Rad);
    const Vec3 camFwd = Rotate(ws.camRot, Vec3{0, 0, 1});

    int bestIdx = -1;
    float bestDot = maxAngleCos;
    for (int i = 0; i < ws.count; ++i) {
        const Vec3 pos = ws.ents[i].pos;
        const float height = (cfg.aimTarget == 1) ? off::kChestHeight : off::kHeadHeight;
        Vec3 target{pos.x, pos.y + height, pos.z};
        Vec3 dir{target.x - ws.camPos.x, target.y - ws.camPos.y, target.z - ws.camPos.z};
        const float len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        if (len < 0.3f) continue;
        dir.x /= len; dir.y /= len; dir.z /= len;
        const float dot = Dot(camFwd, dir);
        if (dot <= 0.0f) continue;
        if (dot > bestDot) {
            bestDot = dot;
            bestIdx = i;
        }
    }
    if (bestIdx < 0) return;

    const Vec3 pos = ws.ents[bestIdx].pos;
    const float height = (cfg.aimTarget == 1) ? off::kChestHeight : off::kHeadHeight;
    const Vec3 target{pos.x, pos.y + height, pos.z};
    Vec3 dir{target.x - ws.camPos.x, target.y - ws.camPos.y, target.z - ws.camPos.z};
    dir = Normalize(dir);

    const Quat desired = LookRotation(dir);
    const int smooth = cfg.aimSmooth < 1 ? 1 : (cfg.aimSmooth > 20 ? 20 : cfg.aimSmooth);
    const float rate = 60.0f / static_cast<float>(smooth);
    if (dt <= 0.0f) dt = 1.0f / 120.0f;
    float alpha = 1.0f - expf(-rate * dt);
    if (alpha > 1.0f) alpha = 1.0f;
    const Quat next = Slerp(ws.camRot, desired, alpha);

    // Rotate the aim pivot first (if present) and then the camera, both in
    // world space, so the shot ray and the view agree.
    if (ws.localFpc) {
        void* rotatePoint = *reinterpret_cast<void**>(
            static_cast<uint8_t*>(ws.localFpc) + off::kFpcRotatePoint);
        if (ValidTransform(rotatePoint)) TransformSetRot(rotatePoint, next);
    }
    TransformSetRot(ws.camTransform, next);
}

} // namespace wwh
