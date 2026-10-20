#pragma once

#include <cmath>
#include <cstring>

namespace cr::interp {

struct Xform {
    float m[12];
    float q[4];
    float s[3];
    bool rigid;
};

inline float dot3(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline void decompose(const float* m, Xform& out) {
    std::memcpy(out.m, m, sizeof(out.m));
    out.rigid = false;

    float col[3][3];
    for (int j = 0; j < 3; j++) {
        col[j][0] = m[j];
        col[j][1] = m[4 + j];
        col[j][2] = m[8 + j];
        out.s[j] = std::sqrt(dot3(col[j], col[j]));
        if (out.s[j] < 1e-6f) {
            return;
        }
        const float inv = 1.0f / out.s[j];
        col[j][0] *= inv;
        col[j][1] *= inv;
        col[j][2] *= inv;
    }

    if (std::fabs(dot3(col[0], col[1])) > 1e-3f || std::fabs(dot3(col[0], col[2])) > 1e-3f || std::fabs(dot3(col[1], col[2])) > 1e-3f) {
        return;
    }

    const float cross[3] = {col[1][1] * col[2][2] - col[1][2] * col[2][1], col[1][2] * col[2][0] - col[1][0] * col[2][2],
                            col[1][0] * col[2][1] - col[1][1] * col[2][0]};
    if (dot3(col[0], cross) <= 0.0f) {
        return;
    }

    const float r00 = col[0][0], r10 = col[0][1], r20 = col[0][2];
    const float r01 = col[1][0], r11 = col[1][1], r21 = col[1][2];
    const float r02 = col[2][0], r12 = col[2][1], r22 = col[2][2];
    const float trace = r00 + r11 + r22;

    float x, y, z, w;
    if (trace > 0.0f) {
        const float k = std::sqrt(trace + 1.0f) * 2.0f;
        w = 0.25f * k;
        x = (r21 - r12) / k;
        y = (r02 - r20) / k;
        z = (r10 - r01) / k;
    } else if (r00 > r11 && r00 > r22) {
        const float k = std::sqrt(1.0f + r00 - r11 - r22) * 2.0f;
        w = (r21 - r12) / k;
        x = 0.25f * k;
        y = (r01 + r10) / k;
        z = (r02 + r20) / k;
    } else if (r11 > r22) {
        const float k = std::sqrt(1.0f + r11 - r00 - r22) * 2.0f;
        w = (r02 - r20) / k;
        x = (r01 + r10) / k;
        y = 0.25f * k;
        z = (r12 + r21) / k;
    } else {
        const float k = std::sqrt(1.0f + r22 - r00 - r11) * 2.0f;
        w = (r10 - r01) / k;
        x = (r02 + r20) / k;
        y = (r12 + r21) / k;
        z = 0.25f * k;
    }

    const float len = std::sqrt(x * x + y * y + z * z + w * w);
    out.q[0] = x / len;
    out.q[1] = y / len;
    out.q[2] = z / len;
    out.q[3] = w / len;
    out.rigid = true;
}

inline void compose(const float* q, const float* s, const float* t, float* out) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float xx = x * x, yy = y * y, zz = z * z;
    const float xy = x * y, xz = x * z, yz = y * z;
    const float wx = w * x, wy = w * y, wz = w * z;

    out[0] = (1.0f - 2.0f * (yy + zz)) * s[0];
    out[1] = 2.0f * (xy - wz) * s[1];
    out[2] = 2.0f * (xz + wy) * s[2];
    out[3] = t[0];
    out[4] = 2.0f * (xy + wz) * s[0];
    out[5] = (1.0f - 2.0f * (xx + zz)) * s[1];
    out[6] = 2.0f * (yz - wx) * s[2];
    out[7] = t[1];
    out[8] = 2.0f * (xz - wy) * s[0];
    out[9] = 2.0f * (yz + wx) * s[1];
    out[10] = (1.0f - 2.0f * (xx + yy)) * s[2];
    out[11] = t[2];
}

inline float quatDot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

inline void slerp(const float* a, const float* b, float t, float* out) {
    float bb[4] = {b[0], b[1], b[2], b[3]};
    float d = quatDot(a, b);
    if (d < 0.0f) {
        d = -d;
        for (float& v : bb) {
            v = -v;
        }
    }

    float ka, kb;
    if (d > 0.9995f) {
        ka = 1.0f - t;
        kb = t;
    } else {
        const float theta = std::acos(d);
        const float inv = 1.0f / std::sin(theta);
        ka = std::sin((1.0f - t) * theta) * inv;
        kb = std::sin(t * theta) * inv;
    }

    float len = 0.0f;
    for (int i = 0; i < 4; i++) {
        out[i] = a[i] * ka + bb[i] * kb;
        len += out[i] * out[i];
    }
    len = 1.0f / std::sqrt(len);
    for (int i = 0; i < 4; i++) {
        out[i] *= len;
    }
}

inline void lerpXform(const Xform& a, const Xform& b, float t, float* out) {
    if (a.rigid && b.rigid) {
        float q[4], s[3], tr[3];
        slerp(a.q, b.q, t, q);
        for (int i = 0; i < 3; i++) {
            s[i] = a.s[i] + (b.s[i] - a.s[i]) * t;
            tr[i] = a.m[i * 4 + 3] + (b.m[i * 4 + 3] - a.m[i * 4 + 3]) * t;
        }
        compose(q, s, tr, out);
        return;
    }

    for (int i = 0; i < 12; i++) {
        out[i] = a.m[i] + (b.m[i] - a.m[i]) * t;
    }
}

inline float translationDistSq(const Xform& a, const Xform& b) {
    const float dx = b.m[3] - a.m[3];
    const float dy = b.m[7] - a.m[7];
    const float dz = b.m[11] - a.m[11];
    return dx * dx + dy * dy + dz * dz;
}

}  // namespace cr::interp
