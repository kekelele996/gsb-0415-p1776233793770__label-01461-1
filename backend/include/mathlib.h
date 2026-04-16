#ifndef MATHLIB_H
#define MATHLIB_H

#include <math.h>
#include <string.h>

/* ============================================================
 * Minimal linear-algebra library (column-major, OpenGL style)
 * ============================================================ */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define DEG2RAD(d) ((float)(d) * (float)(M_PI / 180.0))

/* ---------- vec3 ---------- */
typedef struct { float x, y, z; } vec3;

static inline vec3 v3(float x, float y, float z) { return (vec3){x, y, z}; }
static inline vec3 v3_add(vec3 a, vec3 b) { return v3(a.x+b.x, a.y+b.y, a.z+b.z); }
static inline vec3 v3_sub(vec3 a, vec3 b) { return v3(a.x-b.x, a.y-b.y, a.z-b.z); }
static inline vec3 v3_scale(vec3 a, float s) { return v3(a.x*s, a.y*s, a.z*s); }
static inline float v3_dot(vec3 a, vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static inline float v3_len(vec3 a) { return sqrtf(v3_dot(a, a)); }
static inline vec3 v3_cross(vec3 a, vec3 b) {
    return v3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
}
static inline vec3 v3_norm(vec3 a) {
    float l = v3_len(a);
    return l > 1e-8f ? v3_scale(a, 1.0f/l) : v3(0,0,0);
}
static inline vec3 v3_neg(vec3 a) { return v3(-a.x, -a.y, -a.z); }

/* ---------- mat4 (column-major float[16]) ---------- */
typedef struct { float m[16]; } mat4;

static inline mat4 m4_identity(void) {
    mat4 r;
    memset(&r, 0, sizeof(r));
    r.m[0]=1; r.m[5]=1; r.m[10]=1; r.m[15]=1;
    return r;
}

static inline mat4 m4_mul(mat4 a, mat4 b) {
    mat4 r;
    for (int c = 0; c < 4; c++)
        for (int row = 0; row < 4; row++) {
            float s = 0;
            for (int k = 0; k < 4; k++)
                s += a.m[k*4+row] * b.m[c*4+k];
            r.m[c*4+row] = s;
        }
    return r;
}

static inline mat4 m4_translate(vec3 t) {
    mat4 r = m4_identity();
    r.m[12]=t.x; r.m[13]=t.y; r.m[14]=t.z;
    return r;
}

static inline mat4 m4_perspective(float fov_deg, float aspect, float znear, float zfar) {
    float f = 1.0f / tanf(DEG2RAD(fov_deg) * 0.5f);
    mat4 r;
    memset(&r, 0, sizeof(r));
    r.m[0]  = f / aspect;
    r.m[5]  = f;
    r.m[10] = (zfar + znear) / (znear - zfar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zfar * znear) / (znear - zfar);
    return r;
}

static inline mat4 m4_look_at(vec3 eye, vec3 center, vec3 up) {
    vec3 f = v3_norm(v3_sub(center, eye));
    vec3 s = v3_norm(v3_cross(f, up));
    vec3 u = v3_cross(s, f);
    mat4 r = m4_identity();
    r.m[0]=s.x;  r.m[4]=s.y;  r.m[8] =s.z;
    r.m[1]=u.x;  r.m[5]=u.y;  r.m[9] =u.z;
    r.m[2]=-f.x; r.m[6]=-f.y; r.m[10]=-f.z;
    r.m[12]=-v3_dot(s,eye);
    r.m[13]=-v3_dot(u,eye);
    r.m[14]= v3_dot(f,eye);
    return r;
}

static inline mat4 m4_rotate_y(float deg) {
    float c = cosf(DEG2RAD(deg)), s = sinf(DEG2RAD(deg));
    mat4 r = m4_identity();
    r.m[0]=c;  r.m[8]=s;
    r.m[2]=-s; r.m[10]=c;
    return r;
}

#endif /* MATHLIB_H */
