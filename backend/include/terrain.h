#ifndef TERRAIN_H
#define TERRAIN_H

#include "mathlib.h"
#include <stdlib.h>

/* ============================================================
 * Perlin Noise + Triangle-mesh terrain generator
 * ============================================================ */

/* --- Perlin noise (improved, 2D) --- */

static int perm[512];

static void perlin_init(unsigned int seed) {
    int p[256];
    for (int i = 0; i < 256; i++) p[i] = i;
    /* Fisher-Yates shuffle */
    srand(seed);
    for (int i = 255; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = p[i]; p[i] = p[j]; p[j] = tmp;
    }
    for (int i = 0; i < 512; i++) perm[i] = p[i & 255];
}

static inline float perlin_fade(float t) { return t*t*t*(t*(t*6.0f-15.0f)+10.0f); }
static inline float perlin_lerp(float a, float b, float t) { return a + t*(b - a); }

static inline float perlin_grad(int hash, float x, float y) {
    int h = hash & 7;
    float u = h < 4 ? x : y;
    float v = h < 4 ? y : x;
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

static float perlin2d(float x, float y) {
    int xi = (int)floorf(x) & 255;
    int yi = (int)floorf(y) & 255;
    float xf = x - floorf(x);
    float yf = y - floorf(y);
    float u = perlin_fade(xf);
    float v = perlin_fade(yf);
    int aa = perm[perm[xi]     + yi];
    int ab = perm[perm[xi]     + yi + 1];
    int ba = perm[perm[xi + 1] + yi];
    int bb = perm[perm[xi + 1] + yi + 1];
    return perlin_lerp(
        perlin_lerp(perlin_grad(aa, xf,     yf),     perlin_grad(ba, xf-1, yf),     u),
        perlin_lerp(perlin_grad(ab, xf,     yf-1),   perlin_grad(bb, xf-1, yf-1),   u),
        v);
}

/* --- FBM (fractal Brownian motion): high + low frequency --- */
static float terrain_fbm(float x, float z) {
    float val = 0.0f;
    /* Low frequency — large hills / mountains */
    val += perlin2d(x * 0.005f, z * 0.005f) * 60.0f;
    val += perlin2d(x * 0.01f,  z * 0.01f)  * 30.0f;
    /* Medium frequency — rolling terrain */
    val += perlin2d(x * 0.03f,  z * 0.03f)  * 12.0f;
    /* High frequency — small bumps / detail */
    val += perlin2d(x * 0.1f,   z * 0.1f)   * 3.0f;
    val += perlin2d(x * 0.25f,  z * 0.25f)  * 1.0f;
    return val;
}

/* --- Terrain mesh data --- */
typedef struct {
    float *vertices;   /* interleaved: pos(3) + normal(3) per vertex */
    unsigned int *indices;
    int vertex_count;
    int index_count;
    int grid_size;     /* number of quads per side */
    float spacing;     /* world units between grid points */
    float origin_x, origin_z; /* world-space origin of grid corner */
} Terrain;

static Terrain terrain_generate(int grid_size, float spacing) {
    Terrain t;
    t.grid_size = grid_size;
    t.spacing   = spacing;
    int verts_per_side = grid_size + 1;
    t.vertex_count = verts_per_side * verts_per_side;
    t.index_count  = grid_size * grid_size * 6;
    t.origin_x = -(grid_size * spacing) * 0.5f;
    t.origin_z = -(grid_size * spacing) * 0.5f;

    t.vertices = (float *)malloc((size_t)t.vertex_count * 6 * sizeof(float));
    t.indices  = (unsigned int *)malloc((size_t)t.index_count * sizeof(unsigned int));

    /* Generate height values */
    float *heights = (float *)malloc((size_t)t.vertex_count * sizeof(float));
    for (int z = 0; z < verts_per_side; z++) {
        for (int x = 0; x < verts_per_side; x++) {
            float wx = t.origin_x + (float)x * spacing;
            float wz = t.origin_z + (float)z * spacing;
            heights[z * verts_per_side + x] = terrain_fbm(wx, wz);
        }
    }

    /* Fill vertex buffer with positions + normals */
    for (int z = 0; z < verts_per_side; z++) {
        for (int x = 0; x < verts_per_side; x++) {
            int idx = z * verts_per_side + x;
            float wx = t.origin_x + (float)x * spacing;
            float wz = t.origin_z + (float)z * spacing;
            float hy = heights[idx];

            /* Central-difference normal */
            float hL = (x > 0)                  ? heights[z * verts_per_side + (x-1)] : hy;
            float hR = (x < verts_per_side - 1)  ? heights[z * verts_per_side + (x+1)] : hy;
            float hD = (z > 0)                  ? heights[(z-1) * verts_per_side + x] : hy;
            float hU = (z < verts_per_side - 1)  ? heights[(z+1) * verts_per_side + x] : hy;
            vec3 n = v3_norm(v3(hL - hR, 2.0f * spacing, hD - hU));

            float *v = &t.vertices[idx * 6];
            v[0] = wx;  v[1] = hy;  v[2] = wz;
            v[3] = n.x; v[4] = n.y; v[5] = n.z;
        }
    }

    /* Triangle indices */
    int ii = 0;
    for (int z = 0; z < grid_size; z++) {
        for (int x = 0; x < grid_size; x++) {
            unsigned int tl = (unsigned int)(z * verts_per_side + x);
            unsigned int tr = tl + 1;
            unsigned int bl = tl + (unsigned int)verts_per_side;
            unsigned int br = bl + 1;
            t.indices[ii++] = tl; t.indices[ii++] = bl; t.indices[ii++] = tr;
            t.indices[ii++] = tr; t.indices[ii++] = bl; t.indices[ii++] = br;
        }
    }

    free(heights);
    return t;
}

static void terrain_free(Terrain *t) {
    free(t->vertices);
    free(t->indices);
    t->vertices = NULL;
    t->indices  = NULL;
}

/* Sample terrain height at arbitrary (wx, wz) via bilinear interpolation */
static float terrain_height_at(const Terrain *t, float wx, float wz) {
    float lx = (wx - t->origin_x) / t->spacing;
    float lz = (wz - t->origin_z) / t->spacing;
    int vps = t->grid_size + 1;
    int ix = (int)floorf(lx);
    int iz = (int)floorf(lz);
    if (ix < 0) ix = 0; if (ix >= t->grid_size) ix = t->grid_size - 1;
    if (iz < 0) iz = 0; if (iz >= t->grid_size) iz = t->grid_size - 1;
    float fx = lx - (float)ix;
    float fz = lz - (float)iz;
    float h00 = t->vertices[(iz * vps + ix) * 6 + 1];
    float h10 = t->vertices[(iz * vps + ix + 1) * 6 + 1];
    float h01 = t->vertices[((iz+1) * vps + ix) * 6 + 1];
    float h11 = t->vertices[((iz+1) * vps + ix + 1) * 6 + 1];
    float h0 = h00 + fx * (h10 - h00);
    float h1 = h01 + fx * (h11 - h01);
    return h0 + fz * (h1 - h0);
}

#endif /* TERRAIN_H */
