/* Switch only: xBR, HQ2x and OmniScale on the CPU, for a device with no GPU renderer.  The picture is scaled to twice its
 * size with the algorithms of the shaders (launcher/shaders/*.hlsl) evaluated where those evaluate them at that scale,
 * uploaded as a texture and drawn smoothly over the picture's place.
 *
 * xBR-lv2: Hyllian's, mGBA 0.10.5's copy with its defaults, Copyright (C) 2011-2015 Hyllian, MIT licence (shaders/xBR-LICENSE.txt).
 * HQ2x and OmniScale: SameBoy 1.0.3's Shaders/HQ2x.fsh and OmniScale.fsh, Copyright (c) 2015-2026 Lior Halphon, MIT licence.
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files, to deal in the Software without restriction, subject to the copyright notice and this permission
 * notice being included in all copies or substantial portions of the Software.  THE SOFTWARE IS PROVIDED "AS IS",
 * WITHOUT WARRANTY OF ANY KIND. */
#ifdef __SWITCH__

#include "sdl_filter.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define SCALE_TEXTURE "oracles.scale.texture"
#define SCALE_KEY "oracles.scale.key"

enum { KIND_XBR = 5, KIND_HQ2X = 6, KIND_OMNI = 7 };   /* settings.txt's indices (oracles_settings_filter_names) */

typedef struct { float r, g, b; } c3;
typedef struct { float v[4]; } v4;
typedef struct { int v[4]; } b4;

static const uint32_t *img;
static int iw, ih;
static float lin_lut[256];
static unsigned char gam_lut[4096];
static int luts_done;

static void make_luts(void)
{
    if (luts_done) return;
    for (int i = 0; i < 256; i++) lin_lut[i] = powf((float)i / 255.0f, 2.2f);
    for (int i = 0; i < 4096; i++) {
        const float v = powf((float)i / 4095.0f, 1.0f / 2.2f) * 255.0f + 0.5f;
        gam_lut[i] = (unsigned char)(v > 255.0f ? 255.0f : v);
    }
    luts_done = 1;
}

static inline uint32_t texel(int x, int y)
{
    if (x < 0) x = 0; else if (x >= iw) x = iw - 1;
    if (y < 0) y = 0; else if (y >= ih) y = ih - 1;
    return img[(size_t)y * (size_t)iw + (size_t)x];
}
static inline c3 lin(int x, int y) { const uint32_t p = texel(x, y); return (c3){ lin_lut[(p >> 16) & 255u], lin_lut[(p >> 8) & 255u], lin_lut[p & 255u] }; }
static inline c3 srgb(int x, int y) { const uint32_t p = texel(x, y); return (c3){ (float)((p >> 16) & 255u) / 255.0f, (float)((p >> 8) & 255u) / 255.0f, (float)(p & 255u) / 255.0f }; }
static inline c3 cmul(c3 a, float s) { return (c3){ a.r * s, a.g * s, a.b * s }; }
static inline c3 cmix(c3 a, c3 b, float t) { return (c3){ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }
static inline c3 csum3(c3 a, float wa, c3 b, float wb, c3 c, float wc) { return (c3){ a.r * wa + b.r * wb + c.r * wc, a.g * wa + b.g * wb + c.g * wc, a.b * wa + b.b * wb + c.b * wc }; }
static inline c3 i2(c3 a, float wa, c3 b, float wb) { return cmul(csum3(a, wa, b, wb, a, 0.0f), 1.0f / (wa + wb)); }
static inline c3 i3(c3 a, float wa, c3 b, float wb, c3 c, float wc) { return cmul(csum3(a, wa, b, wb, c, wc), 1.0f / (wa + wb + wc)); }
static inline float sat(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }

/* HQnx's colour space (not YUV, not normalised). */
static int differs(c3 a, c3 b)
{
    const float ya = 0.25f * (a.r + a.g + a.b), yb = 0.25f * (b.r + b.g + b.b);
    const float ua = 0.25f * (a.r - a.b), ub = 0.25f * (b.r - b.b);
    const float va = -0.125f * a.r + 0.25f * a.g - 0.125f * a.b, vb = -0.125f * b.r + 0.25f * b.g - 0.125f * b.b;
    return fabsf(ya - yb) > 0.018f || fabsf(ua - ub) > 0.002f || fabsf(va - vb) > 0.005f;
}

#define P(m, r) ((pattern & (m)) == (r))

static c3 hq2x_pixel(int x, int y, int qx, int qy)
{
    const int ox = qx ? -1 : 1, oy = qy ? -1 : 1;
    const c3 w0 = lin(x - ox, y - oy), w1 = lin(x, y - oy), w3 = lin(x - ox, y), w4 = lin(x, y), w5 = lin(x + ox, y);
    const c3 w2 = lin(x + ox, y - oy), w6 = lin(x - ox, y + oy), w7 = lin(x, y + oy), w8 = lin(x + ox, y + oy);
    int pattern = 0;
    if (differs(w0, w4)) pattern |= 1;
    if (differs(w1, w4)) pattern |= 2;
    if (differs(w2, w4)) pattern |= 4;
    if (differs(w3, w4)) pattern |= 8;
    if (differs(w5, w4)) pattern |= 16;
    if (differs(w6, w4)) pattern |= 32;
    if (differs(w7, w4)) pattern |= 64;
    if (differs(w8, w4)) pattern |= 128;
    if ((P(0xBF,0x37) || P(0xDB,0x13)) && differs(w1, w5)) return i2(w4, 3.0f, w3, 1.0f);
    if ((P(0xDB,0x49) || P(0xEF,0x6D)) && differs(w7, w3)) return i2(w4, 3.0f, w1, 1.0f);
    if ((P(0x0B,0x0B) || P(0xFE,0x4A) || P(0xFE,0x1A)) && differs(w3, w1)) return w4;
    if ((P(0x6F,0x2A) || P(0x5B,0x0A) || P(0xBF,0x3A) || P(0xDF,0x5A) || P(0x9F,0x8A) || P(0xCF,0x8A) || P(0xEF,0x4E) || P(0x3F,0x0E)
         || P(0xFB,0x5A) || P(0xBB,0x8A) || P(0x7F,0x5A) || P(0xAF,0x8A) || P(0xEB,0x8A)) && differs(w3, w1)) return i2(w4, 3.0f, w0, 1.0f);
    if (P(0x0B,0x08)) return i3(w4, 2.0f, w0, 1.0f, w1, 1.0f);
    if (P(0x0B,0x02)) return i3(w4, 2.0f, w0, 1.0f, w3, 1.0f);
    if (P(0x2F,0x2F)) return i3(w4, 4.0f, w3, 1.0f, w1, 1.0f);
    if (P(0xBF,0x37) || P(0xDB,0x13)) return i3(w4, 5.0f, w1, 2.0f, w3, 1.0f);
    if (P(0xDB,0x49) || P(0xEF,0x6D)) return i3(w4, 5.0f, w3, 2.0f, w1, 1.0f);
    if (P(0x1B,0x03) || P(0x4F,0x43) || P(0x8B,0x83) || P(0x6B,0x43)) return i2(w4, 3.0f, w3, 1.0f);
    if (P(0x4B,0x09) || P(0x8B,0x89) || P(0x1F,0x19) || P(0x3B,0x19)) return i2(w4, 3.0f, w1, 1.0f);
    if (P(0x7E,0x2A) || P(0xEF,0xAB) || P(0xBF,0x8F) || P(0x7E,0x0E)) return i3(w4, 2.0f, w3, 3.0f, w1, 3.0f);
    if (P(0xFB,0x6A) || P(0x6F,0x6E) || P(0x3F,0x3E) || P(0xFB,0xFA) || P(0xDF,0xDE) || P(0xDF,0x1E)) return i2(w4, 3.0f, w0, 1.0f);
    if (P(0x0A,0x00) || P(0x4F,0x4B) || P(0x9F,0x1B) || P(0x2F,0x0B) || P(0xBE,0x0A) || P(0xEE,0x0A) || P(0x7E,0x0A) || P(0xEB,0x4B) || P(0x3B,0x1B))
        return i3(w4, 2.0f, w3, 1.0f, w1, 1.0f);
    return i3(w4, 6.0f, w3, 1.0f, w1, 1.0f);
}

/* At twice the picture's size each output pixel stands at 0.25 of its texel's quadrant (the shader folds the other
 * quadrants onto it), and a pixel is 0.5 of an input one: the shader's pixel_size is length(0.5, 0.5). */
static c3 omni_pixel(int x, int y, int qx, int qy)
{
    const int ox = qx ? -1 : 1, oy = qy ? -1 : 1;
    const float px = 0.25f, py = 0.25f, ps = 0.70710678f;
    const c3 w0 = lin(x - ox, y - oy), w1 = lin(x, y - oy), w3 = lin(x - ox, y), w4 = lin(x, y), w5 = lin(x + ox, y);
    const c3 w2 = lin(x + ox, y - oy), w6 = lin(x - ox, y + oy), w7 = lin(x, y + oy), w8 = lin(x + ox, y + oy);
    int pattern = 0;
    if (differs(w0, w4)) pattern |= 1 << 0;
    if (differs(w1, w4)) pattern |= 1 << 1;
    if (differs(w2, w4)) pattern |= 1 << 2;
    if (differs(w3, w4)) pattern |= 1 << 3;
    if (differs(w5, w4)) pattern |= 1 << 4;
    if (differs(w6, w4)) pattern |= 1 << 5;
    if (differs(w7, w4)) pattern |= 1 << 6;
    if (differs(w8, w4)) pattern |= 1 << 7;
    if ((P(0xBF,0x37) || P(0xDB,0x13)) && differs(w1, w5)) return cmix(w4, w3, 0.5f - px);
    if ((P(0xDB,0x49) || P(0xEF,0x6D)) && differs(w7, w3)) return cmix(w4, w1, 0.5f - py);
    if ((P(0x0B,0x0B) || P(0xFE,0x4A) || P(0xFE,0x1A)) && differs(w3, w1)) return w4;
    if ((P(0x6F,0x2A) || P(0x5B,0x0A) || P(0xBF,0x3A) || P(0xDF,0x5A) || P(0x9F,0x8A) || P(0xCF,0x8A) || P(0xEF,0x4E) || P(0x3F,0x0E)
         || P(0xFB,0x5A) || P(0xBB,0x8A) || P(0x7F,0x5A) || P(0xAF,0x8A) || P(0xEB,0x8A)) && differs(w3, w1))
        return cmix(w4, cmix(w4, w0, 0.5f - px), 0.5f - py);
    if (P(0x0B,0x08)) return cmix(cmix(csum3(w0, 0.375f, w1, 0.25f, w4, 0.375f), csum3(w4, 0.5f, w1, 0.5f, w4, 0.0f), px * 2.0f), w4, py * 2.0f);
    if (P(0x0B,0x02)) return cmix(cmix(csum3(w0, 0.375f, w3, 0.25f, w4, 0.375f), csum3(w4, 0.5f, w3, 0.5f, w4, 0.0f), py * 2.0f), w4, px * 2.0f);
    if (P(0x2F,0x2F)) {
        const float dist = hypotf(px - 0.5f, py - 0.5f);
        if (dist < 0.5f - ps / 2.0f) return w4;
        c3 r;
        if (differs(w0, w1) || differs(w0, w3)) r = cmix(w1, w3, py - px + 0.5f);
        else r = cmix(cmix(csum3(w1, 0.375f, w0, 0.25f, w3, 0.375f), w3, py * 2.0f), w1, px * 2.0f);
        if (dist > 0.5f + ps / 2.0f) return r;
        return cmix(w4, r, (dist - 0.5f + ps / 2.0f) / ps);
    }
    if (P(0xBF,0x37) || P(0xDB,0x13)) {
        const float dist = px - 2.0f * py, size = ps * sqrtf(5.0f);
        if (dist > size / 2.0f) return w1;
        const c3 r = cmix(w3, w4, px + 0.5f);
        if (dist < -size / 2.0f) return r;
        return cmix(r, w1, (dist + size / 2.0f) / size);
    }
    if (P(0xDB,0x49) || P(0xEF,0x6D)) {
        const float dist = py - 2.0f * px, size = ps * sqrtf(5.0f);
        if (py - 2.0f * px > size / 2.0f) return w3;
        const c3 r = cmix(w1, w4, px + 0.5f);
        if (dist < -size / 2.0f) return r;
        return cmix(r, w3, (dist + size / 2.0f) / size);
    }
    if (P(0xBF,0x8F) || P(0x7E,0x0E)) {
        const float dist = px + 2.0f * py, size = ps * sqrtf(5.0f);
        if (dist > 1.0f + size / 2.0f) return w4;
        c3 r;
        if (differs(w0, w1) || differs(w0, w3)) r = cmix(w1, w3, py - px + 0.5f);
        else r = cmix(cmix(csum3(w1, 0.375f, w0, 0.25f, w3, 0.375f), w3, py * 2.0f), w1, px * 2.0f);
        if (dist < 1.0f - size / 2.0f) return r;
        return cmix(r, w4, (dist + size / 2.0f - 1.0f) / size);
    }
    if (P(0x7E,0x2A) || P(0xEF,0xAB)) {
        const float dist = py + 2.0f * px, size = ps * sqrtf(5.0f);
        if (py + 2.0f * px > 1.0f + size / 2.0f) return w4;
        c3 r;
        if (differs(w0, w1) || differs(w0, w3)) r = cmix(w1, w3, py - px + 0.5f);
        else r = cmix(cmix(csum3(w1, 0.375f, w0, 0.25f, w3, 0.375f), w3, py * 2.0f), w1, px * 2.0f);
        if (dist < 1.0f - size / 2.0f) return r;
        return cmix(r, w4, (dist + size / 2.0f - 1.0f) / size);
    }
    if (P(0x1B,0x03) || P(0x4F,0x43) || P(0x8B,0x83) || P(0x6B,0x43)) return cmix(w4, w3, 0.5f - px);
    if (P(0x4B,0x09) || P(0x8B,0x89) || P(0x1F,0x19) || P(0x3B,0x19)) return cmix(w4, w1, 0.5f - py);
    if (P(0xFB,0x6A) || P(0x6F,0x6E) || P(0x3F,0x3E) || P(0xFB,0xFA) || P(0xDF,0xDE) || P(0xDF,0x1E)) return cmix(w4, w0, (1.0f - px - py) / 2.0f);
    if (P(0x4F,0x4B) || P(0x9F,0x1B) || P(0x2F,0x0B) || P(0xBE,0x0A) || P(0xEE,0x0A) || P(0x7E,0x0A) || P(0xEB,0x4B) || P(0x3B,0x1B)) {
        const float dist = px + py;
        if (dist > 0.5f + ps / 2.0f) return w4;
        c3 r;
        if (differs(w0, w1) || differs(w0, w3)) r = cmix(w1, w3, py - px + 0.5f);
        else r = cmix(cmix(csum3(w1, 0.375f, w0, 0.25f, w3, 0.375f), w3, py * 2.0f), w1, px * 2.0f);
        if (dist < 0.5f - ps / 2.0f) return r;
        return cmix(r, w4, (dist + ps / 2.0f - 0.5f) / ps);
    }
    if (P(0x0B,0x01)) {
        const c3 mid = cmul(csum3(w1, 1.0f, w3, 1.0f, w1, 0.0f), 0.5f);
        return cmix(cmix(w4, w3, 0.5f - px), cmix(w1, mid, 0.5f - px), 0.5f - py);
    }
    if (P(0x0B,0x00)) return cmix(cmix(w4, w3, 0.5f - px), cmix(w1, w0, 0.5f - px), 0.5f - py);
    const float dist = px + py;
    if (dist > 0.5f + ps / 2.0f) return w4;
    /* More samples to "solve" this diagonal. */
    const c3 x0 = lin(x - ox * 2, y - oy * 2), x1 = lin(x - ox, y - oy * 2), x2 = lin(x, y - oy * 2), x3 = lin(x + ox, y - oy * 2);
    const c3 x4 = lin(x - ox * 2, y - oy), x5 = lin(x - ox * 2, y), x6 = lin(x - ox * 2, y + oy);
    if (differs(x0, w4)) pattern |= 1 << 8;
    if (differs(x1, w4)) pattern |= 1 << 9;
    if (differs(x2, w4)) pattern |= 1 << 10;
    if (differs(x3, w4)) pattern |= 1 << 11;
    if (differs(x4, w4)) pattern |= 1 << 12;
    if (differs(x5, w4)) pattern |= 1 << 13;
    if (differs(x6, w4)) pattern |= 1 << 14;
    int diagonal_bias = -7;
    while (pattern != 0) { diagonal_bias += pattern & 1; pattern >>= 1; }
    if (diagonal_bias <= 0) {
        const c3 r = cmix(w1, w3, py - px + 0.5f);
        if (dist < 0.5f - ps / 2.0f) return r;
        return cmix(r, w4, (dist + ps / 2.0f - 0.5f) / ps);
    }
    return w4;
}

static inline float luma1(c3 c) { return (0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b) * 48.0f; }
static inline v4 luma4(c3 p, c3 q, c3 r, c3 s) { return (v4){ { luma1(p), luma1(q), luma1(r), luma1(s) } }; }
static inline v4 swz(v4 a, int i, int j, int k, int l) { return (v4){ { a.v[i], a.v[j], a.v[k], a.v[l] } }; }
static inline v4 df4(v4 a, v4 b) { return (v4){ { fabsf(a.v[0] - b.v[0]), fabsf(a.v[1] - b.v[1]), fabsf(a.v[2] - b.v[2]), fabsf(a.v[3] - b.v[3]) } }; }
static inline float cdf(c3 a, c3 b) { return fabsf(a.r - b.r) + fabsf(a.g - b.g) + fabsf(a.b - b.b); }
static v4 wdist(v4 a, v4 b, v4 c, v4 d, v4 e, v4 f, v4 g, v4 h)
{
    const v4 ab = df4(a, b), ac = df4(a, c), de = df4(d, e), df = df4(d, f), gh = df4(g, h);
    v4 r;
    for (int i = 0; i < 4; i++) r.v[i] = ab.v[i] + ac.v[i] + de.v[i] + df.v[i] + 4.0f * gh.v[i];
    return r;
}

/* Hyllian's xBR-lv2 (Y weight 48, equality threshold 25, lv2 coefficient 2), at twice the picture's size: the pixel
 * stands at 0.25 or 0.75 of its texel, and the scale it anti-aliases for is 2. */
static c3 xbr_pixel(int x, int y, int qx, int qy)
{
    static const float Ao[4] = { 1, -1, -1, 1 }, Bo[4] = { 1, 1, -1, -1 }, Co[4] = { 1.5f, 0.5f, -0.5f, 0.5f };
    static const float Bx[4] = { 0.5f, 2, -0.5f, -2 }, Cx[4] = { 1, 1, -0.5f, 0 };
    static const float By[4] = { 2, 0.5f, -2, -0.5f }, Cy[4] = { 2, 0, -1, 0.5f };
    static const float delta[4] = { 0.5f, 0.5f, 0.5f, 0.5f }, deltaL[4] = { 0.25f, 0.5f, 0.25f, 0.5f }, deltaU[4] = { 0.5f, 0.25f, 0.5f, 0.25f };
    const float fpx = qx ? 0.75f : 0.25f, fpy = qy ? 0.75f : 0.25f;
    const c3 A1 = srgb(x - 1, y - 2), B1 = srgb(x, y - 2), C1 = srgb(x + 1, y - 2);
    const c3 A = srgb(x - 1, y - 1), B = srgb(x, y - 1), C = srgb(x + 1, y - 1);
    const c3 D = srgb(x - 1, y), E = srgb(x, y), F = srgb(x + 1, y);
    const c3 G = srgb(x - 1, y + 1), H = srgb(x, y + 1), I = srgb(x + 1, y + 1);
    const c3 G5 = srgb(x - 1, y + 2), H5 = srgb(x, y + 2), I5 = srgb(x + 1, y + 2);
    const c3 A0 = srgb(x - 2, y - 1), D0 = srgb(x - 2, y), G0 = srgb(x - 2, y + 1);
    const c3 C4 = srgb(x + 2, y - 1), F4 = srgb(x + 2, y), I4 = srgb(x + 2, y + 1);
    const v4 b = luma4(B, D, H, F), c = luma4(C, A, G, I), e = luma4(E, E, E, E);
    const v4 d = swz(b, 1, 2, 3, 0), f = swz(b, 3, 0, 1, 2), g = swz(c, 2, 3, 0, 1), h = swz(b, 2, 3, 0, 1), i = swz(c, 3, 0, 1, 2);
    const v4 i4 = luma4(I4, C1, A0, G5), i5 = luma4(I5, C4, A1, G0), h5 = luma4(H5, F4, B1, D0), f4 = swz(h5, 1, 2, 3, 0);
    const v4 wd1 = wdist(e, c, g, i, h5, f4, h, f), wd2 = wdist(h, d, i5, f, i4, b, e, i);
    const v4 d_fg = df4(f, g), d_hc = df4(h, c), d_ec = df4(e, c), d_eg = df4(e, g), d_ef = df4(e, f), d_eh = df4(e, h);
    b4 edri, edr, left, up;
    for (int k = 0; k < 4; k++) {
        const int lv0 = e.v[k] != f.v[k] && e.v[k] != h.v[k];
        edri.v[k] = wd1.v[k] <= wd2.v[k] && lv0;
        edr.v[k] = wd1.v[k] < wd2.v[k] && lv0;
        left.v[k] = 2.0f * d_fg.v[k] <= d_hc.v[k] && e.v[k] != g.v[k] && d.v[k] != g.v[k];
        up.v[k] = d_fg.v[k] >= 2.0f * d_hc.v[k] && e.v[k] != c.v[k] && b.v[k] != c.v[k];
    }
    float max_k[4], px_k[4];
    for (int k = 0; k < 4; k++) {
        edr.v[k] = edr.v[k] && !(edri.v[(k + 1) % 4] && edri.v[(k + 3) % 4]);
        left.v[k] = left.v[k] && edr.v[k] && d_ec.v[k] < 25.0f;
        up.v[k] = up.v[k] && edr.v[k] && d_eg.v[k] < 25.0f;
        const float fx = Ao[k] * fpy + Bo[k] * fpx, fxl = Ao[k] * fpy + Bx[k] * fpx, fxu = Ao[k] * fpy + By[k] * fpx;
        const float f45i = sat((fx + delta[k] - Co[k] - 0.25f) / (2.0f * delta[k])) * (float)edri.v[k];
        const float f45 = sat((fx + delta[k] - Co[k]) / (2.0f * delta[k])) * (float)edr.v[k];
        const float f30 = sat((fxl + deltaL[k] - Cx[k]) / (2.0f * deltaL[k])) * (float)left.v[k];
        const float f60 = sat((fxu + deltaU[k] - Cy[k]) / (2.0f * deltaU[k])) * (float)up.v[k];
        const float m1 = f30 > f60 ? f30 : f60, m2 = f45 > f45i ? f45 : f45i;
        max_k[k] = m1 > m2 ? m1 : m2;
        px_k[k] = d_ef.v[k] <= d_eh.v[k] ? 1.0f : 0.0f;
    }
    c3 res1 = E, res2 = E;
    res1 = cmix(res1, cmix(H, F, px_k[0]), max_k[0]);
    res1 = cmix(res1, cmix(B, D, px_k[2]), max_k[2]);
    res2 = cmix(res2, cmix(F, B, px_k[1]), max_k[1]);
    res2 = cmix(res2, cmix(D, H, px_k[3]), max_k[3]);
    return cdf(E, res2) >= cdf(E, res1) ? res2 : res1;
}

static inline unsigned same(uint32_t a, uint32_t b) { return ((a ^ b) & 0x00ffffffu) == 0; }
static inline uint32_t pack_gamma(c3 c) { return 0xff000000u | (uint32_t)gam_lut[(int)(sat(c.r) * 4095.0f + 0.5f)] << 16 | (uint32_t)gam_lut[(int)(sat(c.g) * 4095.0f + 0.5f)] << 8 | gam_lut[(int)(sat(c.b) * 4095.0f + 0.5f)]; }
static inline uint32_t pack_plain(c3 c) { return 0xff000000u | (uint32_t)(sat(c.r) * 255.0f + 0.5f) << 16 | (uint32_t)(sat(c.g) * 255.0f + 0.5f) << 8 | (uint32_t)(sat(c.b) * 255.0f + 0.5f); }

static void compute(int kind, uint32_t *out, int w, int h)
{
    const int ow = 2 * w;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const uint32_t e = texel(x, y);
            /* Where its neighbours the algorithm looks at are the pixel's own colour, every quadrant is that colour. */
            int flat = same(e, texel(x, y - 1)) && same(e, texel(x - 1, y)) && same(e, texel(x + 1, y)) && same(e, texel(x, y + 1));
            if (flat && kind != KIND_XBR)
                flat = same(e, texel(x - 1, y - 1)) && same(e, texel(x + 1, y - 1)) && same(e, texel(x - 1, y + 1)) && same(e, texel(x + 1, y + 1));
            if (flat) {
                const uint32_t o = e | 0xff000000u;
                uint32_t *line = out + (size_t)(2 * y) * (size_t)ow + (size_t)(2 * x);
                line[0] = line[1] = line[ow] = line[ow + 1] = o;
                continue;
            }
            for (int qy = 0; qy < 2; qy++)
                for (int qx = 0; qx < 2; qx++) {
                    uint32_t *o = out + (size_t)(2 * y + qy) * (size_t)ow + (size_t)(2 * x + qx);
                    if (kind == KIND_XBR) *o = pack_plain(xbr_pixel(x, y, qx, qy));
                    else *o = pack_gamma(kind == KIND_HQ2X ? hq2x_pixel(x, y, qx, qy) : omni_pixel(x, y, qx, qy));
                }
        }
}

int oracles_switch_cpu_filter(void)
{
    const int kind = oracles_sdl_filter_index();
    return kind >= KIND_XBR && kind <= KIND_OMNI;
}

static uint32_t *cur, *prev, *out;
static size_t buffer_pixels;
static int valid;

int oracles_switch_scaled_draw(SDL_Renderer *renderer, const void *pixels, size_t pitch_bytes, int w, int h, const SDL_FRect *part)
{
    const int kind = oracles_sdl_filter_index();
    if (kind < KIND_XBR || kind > KIND_OMNI || !pixels || w <= 0 || h <= 0 || w > 1024 || h > 1024 || (pitch_bytes & 3u)) return 0;
    const SDL_PropertiesID props = SDL_GetRendererProperties(renderer);
    if (!props) return 0;
    make_luts();
    const Sint64 key = (Sint64)w | (Sint64)h << 16 | (Sint64)kind << 32;
    SDL_Texture *texture = SDL_GetPointerProperty(props, SCALE_TEXTURE, NULL);
    if (!texture || SDL_GetNumberProperty(props, SCALE_KEY, 0) != key) {
        if (texture) SDL_DestroyTexture(texture);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 2 * w, 2 * h);
        SDL_SetPointerProperty(props, SCALE_TEXTURE, texture);
        SDL_SetNumberProperty(props, SCALE_KEY, key);
        valid = 0;
        if (!texture) return 0;
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
    }
    const size_t n = (size_t)w * (size_t)h;
    if (n != buffer_pixels) {
        free(cur); free(prev); free(out);
        cur = malloc(n * sizeof *cur); prev = malloc(n * sizeof *prev); out = malloc(4 * n * sizeof *out);
        buffer_pixels = (cur && prev && out) ? n : 0;
        valid = 0;
        if (!buffer_pixels) { free(cur); free(prev); free(out); cur = prev = out = NULL; return 0; }
    }
    for (int y = 0; y < h; y++) memcpy(cur + (size_t)y * (size_t)w, (const uint8_t *)pixels + (size_t)y * pitch_bytes, (size_t)w * sizeof *cur);
    if (!valid || memcmp(cur, prev, n * sizeof *cur) != 0) {
        img = cur; iw = w; ih = h;
        compute(kind, out, w, h);
        if (!SDL_UpdateTexture(texture, NULL, out, 2 * w * (int)sizeof *out)) return 0;
        memcpy(prev, cur, n * sizeof *cur);
        valid = 1;
    }
    SDL_FRect src;
    if (part) src = (SDL_FRect){ part->x * 2.0f, part->y * 2.0f, part->w * 2.0f, part->h * 2.0f };
    return SDL_RenderTexture(renderer, texture, part ? &src : NULL, NULL) ? 1 : 0;
}

#endif
