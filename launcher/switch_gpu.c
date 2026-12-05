/* Switch only: xBR, HQ2x and OmniScale on the GPU, through GL ES 3 beside the usual renderer, which has no shaders of
 * its own here.  The picture is filtered at the size it has on the screen into a texture of the renderer's, which the
 * renderer then draws as it is; the shaders are launcher/shaders/*.hlsl in GLSL, as they stand.  Where the GL context
 * is not ES 3, a shader does not build or GL reports an error, none of this is used and the CPU's filters
 * (switch_scale.c) serve.
 *
 * xBR-lv2: Hyllian's, mGBA 0.10.5's copy with its defaults, Copyright (C) 2011-2015 Hyllian, MIT licence (shaders/xBR-LICENSE.txt).
 * HQ2x and OmniScale: SameBoy 1.0.3's Shaders/HQ2x.fsh and OmniScale.fsh, Copyright (c) 2015-2026 Lior Halphon, MIT licence.
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files, to deal in the Software without restriction, subject to the copyright notice and this permission
 * notice being included in all copies or substantial portions of the Software.  THE SOFTWARE IS PROVIDED "AS IS",
 * WITHOUT WARRANTY OF ANY KIND. */
#ifdef __SWITCH__

#include "sdl_filter.h"

/* GL ES 3's names, written here: the GLES2 headers are not on this target's include path (SDL's copy of them includes
 * GLES2/gl2platform.h), and the functions come from SDL_GL_GetProcAddress. */
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLubyte;
typedef unsigned int GLuint;
typedef float GLfloat;
typedef char GLchar;
#define GL_TRIANGLES 0x0004
#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_TEST 0x0B71
#define GL_STENCIL_TEST 0x0B90
#define GL_BLEND 0x0BE2
#define GL_SCISSOR_TEST 0x0C11
#define GL_TEXTURE_2D 0x0DE1
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_TEXTURE0 0x84C0
#define GL_ACTIVE_TEXTURE 0x84E0
#define GL_VERTEX_ATTRIB_ARRAY_ENABLED 0x8622
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_CURRENT_PROGRAM 0x8B8D
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_BINDING 0x8CA6
#define GL_FRAMEBUFFER 0x8D40
#include <stdio.h>
#include <string.h>

void oracles_switch_step(const char *what);   /* main.c */

#ifdef GL_APIENTRY
#define ORC_GL_CALL GL_APIENTRY
#else
#define ORC_GL_CALL
#endif

#define ORC_GL_FUNCTIONS(X) \
    X(const GLubyte *, GetString, (GLenum name)) \
    X(void, GetIntegerv, (GLenum pname, GLint *data)) \
    X(GLenum, GetError, (void)) \
    X(GLuint, CreateShader, (GLenum type)) \
    X(void, ShaderSource, (GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length)) \
    X(void, CompileShader, (GLuint shader)) \
    X(void, GetShaderiv, (GLuint shader, GLenum pname, GLint *params)) \
    X(void, GetShaderInfoLog, (GLuint shader, GLsizei size, GLsizei *length, GLchar *log)) \
    X(void, DeleteShader, (GLuint shader)) \
    X(GLuint, CreateProgram, (void)) \
    X(void, AttachShader, (GLuint program, GLuint shader)) \
    X(void, LinkProgram, (GLuint program)) \
    X(void, GetProgramiv, (GLuint program, GLenum pname, GLint *params)) \
    X(void, GetProgramInfoLog, (GLuint program, GLsizei size, GLsizei *length, GLchar *log)) \
    X(void, UseProgram, (GLuint program)) \
    X(GLint, GetUniformLocation, (GLuint program, const GLchar *name)) \
    X(void, Uniform1i, (GLint location, GLint v0)) \
    X(void, Uniform4f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3)) \
    X(void, GenFramebuffers, (GLsizei n, GLuint *ids)) \
    X(void, DeleteFramebuffers, (GLsizei n, const GLuint *ids)) \
    X(void, BindFramebuffer, (GLenum target, GLuint framebuffer)) \
    X(void, FramebufferTexture2D, (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
    X(GLenum, CheckFramebufferStatus, (GLenum target)) \
    X(void, ActiveTexture, (GLenum texture)) \
    X(void, BindTexture, (GLenum target, GLuint texture)) \
    X(void, Viewport, (GLint x, GLint y, GLsizei width, GLsizei height)) \
    X(void, DrawArrays, (GLenum mode, GLint first, GLsizei count)) \
    X(void, Enable, (GLenum cap)) \
    X(void, Disable, (GLenum cap)) \
    X(GLboolean, IsEnabled, (GLenum cap)) \
    X(void, GetVertexAttribiv, (GLuint index, GLenum pname, GLint *params)) \
    X(void, EnableVertexAttribArray, (GLuint index)) \
    X(void, DisableVertexAttribArray, (GLuint index))

#define ORC_DECLARE(ret, name, args) static ret (ORC_GL_CALL *gl_##name) args;
ORC_GL_FUNCTIONS(ORC_DECLARE)
#undef ORC_DECLARE

static int load_functions(void)
{
    int missing = 0;
#define ORC_LOAD(ret, name, args) \
    gl_##name = (__typeof__(gl_##name))SDL_GL_GetProcAddress("gl" #name); \
    if (!gl_##name) missing++;
    ORC_GL_FUNCTIONS(ORC_LOAD)
#undef ORC_LOAD
    return missing == 0;
}

/* The shaders' text: GLSL ES 3.00, stringised from the code as it reads here. */
#define GLSL(...) #__VA_ARGS__

static const char vertex_source[] = "#version 300 es\n" GLSL(
    void main() {
        vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
        gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
    }
);

/* u_view: the part of the picture drawn (x, y in texels) and the screen's pixels a texel (z, w).  The picture is read
 * with texelFetch, texel by texel, as the HLSL reads the centres of its neighbours; its bytes are B, G, R, A in the
 * texture's RGBA. */
static const char common_source[] = GLSL(
    precision highp float;
    precision highp int;
    precision highp sampler2D;
    uniform sampler2D u_tex;
    uniform vec4 u_view;
    out vec4 o_color;
    const float GAMMA = 2.2;
    ivec2 tsize;
    ivec2 base;
    vec2 texel;
    vec2 fp;
    int pattern;
    void setup() {
        tsize = textureSize(u_tex, 0);
        texel = u_view.xy + gl_FragCoord.xy / u_view.zw;
        base = ivec2(floor(texel));
        fp = fract(texel);
    }
    vec4 fetch(ivec2 p) {
        return texelFetch(u_tex, clamp(p, ivec2(0), tsize - ivec2(1)), 0).bgra;
    }
    vec3 lin(ivec2 p) {
        return pow(max(fetch(p).rgb, vec3(0.0)), vec3(GAMMA));
    }
    vec3 hqs(vec3 c) {
        return vec3(0.25 * c.r + 0.25 * c.g + 0.25 * c.b, 0.25 * c.r - 0.25 * c.b, -0.125 * c.r + 0.25 * c.g - 0.125 * c.b);
    }
    bool dif(vec3 a, vec3 b) {
        vec3 d = abs(hqs(a) - hqs(b));
        return d.x > 0.018 || d.y > 0.002 || d.z > 0.005;
    }
    bool P(int m, int r) {
        return (pattern & m) == r;
    }
    vec3 i2(vec3 c1, float w1, vec3 c2, float w2) {
        return (c1 * w1 + c2 * w2) / (w1 + w2);
    }
    vec3 i3(vec3 c1, float w1, vec3 c2, float w2, vec3 c3, float w3) {
        return (c1 * w1 + c2 * w2 + c3 * w3) / (w1 + w2 + w3);
    }
);

static const char xbr_source[] = GLSL(
    const vec4 Ao = vec4(1.0, -1.0, -1.0, 1.0);
    const vec4 Bo = vec4(1.0, 1.0, -1.0, -1.0);
    const vec4 Co = vec4(1.5, 0.5, -0.5, 0.5);
    const vec4 Ax = vec4(1.0, -1.0, -1.0, 1.0);
    const vec4 Bx = vec4(0.5, 2.0, -0.5, -2.0);
    const vec4 Cx = vec4(1.0, 1.0, -0.5, 0.0);
    const vec4 Ay = vec4(1.0, -1.0, -1.0, 1.0);
    const vec4 By = vec4(2.0, 0.5, -2.0, -0.5);
    const vec4 Cy = vec4(2.0, 0.0, -1.0, 0.5);
    const vec4 Ci = vec4(0.25, 0.25, 0.25, 0.25);
    const vec3 Yw = vec3(0.2126, 0.7152, 0.0722);
    vec3 rgb_at(int x, int y) {
        return fetch(base + ivec2(x, y)).rgb;
    }
    vec4 luma4(vec3 p, vec3 q, vec3 r, vec3 s) {
        return vec4(dot(p, Yw), dot(q, Yw), dot(r, Yw), dot(s, Yw)) * 48.0;
    }
    vec4 df4(vec4 a, vec4 b) {
        return abs(a - b);
    }
    float c_df(vec3 a, vec3 b) {
        vec3 d = abs(a - b);
        return d.r + d.g + d.b;
    }
    bvec4 and4(bvec4 a, bvec4 b) {
        return bvec4(a.x && b.x, a.y && b.y, a.z && b.z, a.w && b.w);
    }
    vec4 wdist(vec4 a, vec4 b, vec4 c, vec4 d, vec4 e, vec4 f, vec4 g, vec4 h) {
        return df4(a, b) + df4(a, c) + df4(d, e) + df4(d, f) + 4.0 * df4(g, h);
    }
    vec3 xbr() {
        float scale = u_view.z;
        vec4 delta = vec4(1.0 / scale);
        vec4 deltaL = vec4(0.5 / scale, 1.0 / scale, 0.5 / scale, 1.0 / scale);
        vec4 deltaU = deltaL.yxwz;
        vec3 A1 = rgb_at(-1, -2), B1 = rgb_at(0, -2), C1 = rgb_at(1, -2);
        vec3 A = rgb_at(-1, -1), B = rgb_at(0, -1), C = rgb_at(1, -1);
        vec3 D = rgb_at(-1, 0), E = rgb_at(0, 0), F = rgb_at(1, 0);
        vec3 G = rgb_at(-1, 1), H = rgb_at(0, 1), I = rgb_at(1, 1);
        vec3 G5 = rgb_at(-1, 2), H5 = rgb_at(0, 2), I5 = rgb_at(1, 2);
        vec3 A0 = rgb_at(-2, -1), D0 = rgb_at(-2, 0), G0 = rgb_at(-2, 1);
        vec3 C4 = rgb_at(2, -1), F4 = rgb_at(2, 0), I4 = rgb_at(2, 1);
        vec4 b = luma4(B, D, H, F);
        vec4 c = luma4(C, A, G, I);
        vec4 e = luma4(E, E, E, E);
        vec4 d = b.yzwx;
        vec4 f = b.wxyz;
        vec4 g = c.zwxy;
        vec4 h = b.zwxy;
        vec4 i = c.wxyz;
        vec4 i4 = luma4(I4, C1, A0, G5);
        vec4 i5 = luma4(I5, C4, A1, G0);
        vec4 h5 = luma4(H5, F4, B1, D0);
        vec4 f4 = h5.yzwx;
        vec4 fx = Ao * fp.y + Bo * fp.x;
        vec4 fx_left = Ax * fp.y + Bx * fp.x;
        vec4 fx_up = Ay * fp.y + By * fp.x;
        bvec4 lv0 = and4(notEqual(e, f), notEqual(e, h));
        bvec4 lv2_left = and4(notEqual(e, g), notEqual(d, g));
        bvec4 lv2_up = and4(notEqual(e, c), notEqual(b, c));
        vec4 fx45i = clamp((fx + delta - Co - Ci) / (2.0 * delta), 0.0, 1.0);
        vec4 fx45 = clamp((fx + delta - Co) / (2.0 * delta), 0.0, 1.0);
        vec4 fx30 = clamp((fx_left + deltaL - Cx) / (2.0 * deltaL), 0.0, 1.0);
        vec4 fx60 = clamp((fx_up + deltaU - Cy) / (2.0 * deltaU), 0.0, 1.0);
        vec4 wd1 = wdist(e, c, g, i, h5, f4, h, f);
        vec4 wd2 = wdist(h, d, i5, f, i4, b, e, i);
        bvec4 edri = and4(lessThanEqual(wd1, wd2), lv0);
        bvec4 edr = and4(lessThan(wd1, wd2), lv0);
        bvec4 edr_left = and4(lessThanEqual(2.0 * df4(f, g), df4(h, c)), lv2_left);
        bvec4 edr_up = and4(greaterThanEqual(df4(f, g), 2.0 * df4(h, c)), lv2_up);
        edr = and4(edr, not(and4(edri.yzwx, edri.wxyz)));
        edr_left = and4(and4(edr_left, edr), lessThan(df4(e, c), vec4(25.0)));
        edr_up = and4(and4(edr_up, edr), lessThan(df4(e, g), vec4(25.0)));
        fx45 *= vec4(edr);
        fx30 *= vec4(edr_left);
        fx60 *= vec4(edr_up);
        fx45i *= vec4(edri);
        vec4 px = vec4(lessThanEqual(df4(e, f), df4(e, h)));
        vec4 maximos = max(max(fx30, fx60), max(fx45, fx45i));
        vec3 res1 = E;
        res1 = mix(res1, mix(H, F, px.x), maximos.x);
        res1 = mix(res1, mix(B, D, px.z), maximos.z);
        vec3 res2 = E;
        res2 = mix(res2, mix(F, B, px.y), maximos.y);
        res2 = mix(res2, mix(D, H, px.w), maximos.w);
        return mix(res1, res2, step(c_df(E, res1), c_df(E, res2)));
    }
    void main() {
        setup();
        o_color = vec4(xbr(), 1.0);
    }
);

static const char hq2x_source[] = GLSL(
    vec3 scale_hq() {
        vec2 o = vec2(1.0, 1.0);
        if (fp.x > 0.5) o.x = -o.x;
        if (fp.y > 0.5) o.y = -o.y;
        ivec2 q = ivec2(o);
        vec3 w0 = lin(base + ivec2(-q.x, -q.y));
        vec3 w1 = lin(base + ivec2(0, -q.y));
        vec3 w2 = lin(base + ivec2(q.x, -q.y));
        vec3 w3 = lin(base + ivec2(-q.x, 0));
        vec3 w4 = lin(base);
        vec3 w5 = lin(base + ivec2(q.x, 0));
        vec3 w6 = lin(base + ivec2(-q.x, q.y));
        vec3 w7 = lin(base + ivec2(0, q.y));
        vec3 w8 = lin(base + q);
        pattern = 0;
        if (dif(w0, w4)) pattern |= 1;
        if (dif(w1, w4)) pattern |= 2;
        if (dif(w2, w4)) pattern |= 4;
        if (dif(w3, w4)) pattern |= 8;
        if (dif(w5, w4)) pattern |= 16;
        if (dif(w6, w4)) pattern |= 32;
        if (dif(w7, w4)) pattern |= 64;
        if (dif(w8, w4)) pattern |= 128;
        if ((P(0xBF, 0x37) || P(0xDB, 0x13)) && dif(w1, w5)) return i2(w4, 3.0, w3, 1.0);
        if ((P(0xDB, 0x49) || P(0xEF, 0x6D)) && dif(w7, w3)) return i2(w4, 3.0, w1, 1.0);
        if ((P(0x0B, 0x0B) || P(0xFE, 0x4A) || P(0xFE, 0x1A)) && dif(w3, w1)) return w4;
        if ((P(0x6F, 0x2A) || P(0x5B, 0x0A) || P(0xBF, 0x3A) || P(0xDF, 0x5A) || P(0x9F, 0x8A) || P(0xCF, 0x8A) || P(0xEF, 0x4E)
             || P(0x3F, 0x0E) || P(0xFB, 0x5A) || P(0xBB, 0x8A) || P(0x7F, 0x5A) || P(0xAF, 0x8A) || P(0xEB, 0x8A)) && dif(w3, w1))
            return i2(w4, 3.0, w0, 1.0);
        if (P(0x0B, 0x08)) return i3(w4, 2.0, w0, 1.0, w1, 1.0);
        if (P(0x0B, 0x02)) return i3(w4, 2.0, w0, 1.0, w3, 1.0);
        if (P(0x2F, 0x2F)) return i3(w4, 4.0, w3, 1.0, w1, 1.0);
        if (P(0xBF, 0x37) || P(0xDB, 0x13)) return i3(w4, 5.0, w1, 2.0, w3, 1.0);
        if (P(0xDB, 0x49) || P(0xEF, 0x6D)) return i3(w4, 5.0, w3, 2.0, w1, 1.0);
        if (P(0x1B, 0x03) || P(0x4F, 0x43) || P(0x8B, 0x83) || P(0x6B, 0x43)) return i2(w4, 3.0, w3, 1.0);
        if (P(0x4B, 0x09) || P(0x8B, 0x89) || P(0x1F, 0x19) || P(0x3B, 0x19)) return i2(w4, 3.0, w1, 1.0);
        if (P(0x7E, 0x2A) || P(0xEF, 0xAB) || P(0xBF, 0x8F) || P(0x7E, 0x0E)) return i3(w4, 2.0, w3, 3.0, w1, 3.0);
        if (P(0xFB, 0x6A) || P(0x6F, 0x6E) || P(0x3F, 0x3E) || P(0xFB, 0xFA) || P(0xDF, 0xDE) || P(0xDF, 0x1E)) return i2(w4, 3.0, w0, 1.0);
        if (P(0x0A, 0x00) || P(0x4F, 0x4B) || P(0x9F, 0x1B) || P(0x2F, 0x0B) || P(0xBE, 0x0A) || P(0xEE, 0x0A) || P(0x7E, 0x0A)
            || P(0xEB, 0x4B) || P(0x3B, 0x1B)) return i3(w4, 2.0, w3, 1.0, w1, 1.0);
        return i3(w4, 6.0, w3, 1.0, w1, 1.0);
    }
    void main() {
        setup();
        o_color = vec4(pow(max(scale_hq(), vec3(0.0)), vec3(1.0 / GAMMA)), 1.0);
    }
);

static const char omni_source[] = GLSL(
    vec3 scale_omni() {
        vec2 o = vec2(1.0, 1.0);
        vec2 p = fp;
        if (p.x > 0.5) { o.x = -o.x; p.x = 1.0 - p.x; }
        if (p.y > 0.5) { o.y = -o.y; p.y = 1.0 - p.y; }
        ivec2 q = ivec2(o);
        vec3 w0 = lin(base + ivec2(-q.x, -q.y));
        vec3 w1 = lin(base + ivec2(0, -q.y));
        vec3 w2 = lin(base + ivec2(q.x, -q.y));
        vec3 w3 = lin(base + ivec2(-q.x, 0));
        vec3 w4 = lin(base);
        vec3 w5 = lin(base + ivec2(q.x, 0));
        vec3 w6 = lin(base + ivec2(-q.x, q.y));
        vec3 w7 = lin(base + ivec2(0, q.y));
        vec3 w8 = lin(base + q);
        pattern = 0;
        if (dif(w0, w4)) pattern |= 1 << 0;
        if (dif(w1, w4)) pattern |= 1 << 1;
        if (dif(w2, w4)) pattern |= 1 << 2;
        if (dif(w3, w4)) pattern |= 1 << 3;
        if (dif(w5, w4)) pattern |= 1 << 4;
        if (dif(w6, w4)) pattern |= 1 << 5;
        if (dif(w7, w4)) pattern |= 1 << 6;
        if (dif(w8, w4)) pattern |= 1 << 7;
        float ps = length(1.0 / u_view.zw);
        if ((P(0xBF, 0x37) || P(0xDB, 0x13)) && dif(w1, w5)) return mix(w4, w3, 0.5 - p.x);
        if ((P(0xDB, 0x49) || P(0xEF, 0x6D)) && dif(w7, w3)) return mix(w4, w1, 0.5 - p.y);
        if ((P(0x0B, 0x0B) || P(0xFE, 0x4A) || P(0xFE, 0x1A)) && dif(w3, w1)) return w4;
        if ((P(0x6F, 0x2A) || P(0x5B, 0x0A) || P(0xBF, 0x3A) || P(0xDF, 0x5A) || P(0x9F, 0x8A) || P(0xCF, 0x8A) || P(0xEF, 0x4E)
             || P(0x3F, 0x0E) || P(0xFB, 0x5A) || P(0xBB, 0x8A) || P(0x7F, 0x5A) || P(0xAF, 0x8A) || P(0xEB, 0x8A)) && dif(w3, w1))
            return mix(w4, mix(w4, w0, 0.5 - p.x), 0.5 - p.y);
        if (P(0x0B, 0x08)) return mix(mix(w0 * 0.375 + w1 * 0.25 + w4 * 0.375, w4 * 0.5 + w1 * 0.5, p.x * 2.0), w4, p.y * 2.0);
        if (P(0x0B, 0x02)) return mix(mix(w0 * 0.375 + w3 * 0.25 + w4 * 0.375, w4 * 0.5 + w3 * 0.5, p.y * 2.0), w4, p.x * 2.0);
        if (P(0x2F, 0x2F)) {
            float dist = length(p - vec2(0.5, 0.5));
            if (dist < 0.5 - ps / 2.0) return w4;
            vec3 r;
            if (dif(w0, w1) || dif(w0, w3)) r = mix(w1, w3, p.y - p.x + 0.5);
            else r = mix(mix(w1 * 0.375 + w0 * 0.25 + w3 * 0.375, w3, p.y * 2.0), w1, p.x * 2.0);
            if (dist > 0.5 + ps / 2.0) return r;
            return mix(w4, r, (dist - 0.5 + ps / 2.0) / ps);
        }
        if (P(0xBF, 0x37) || P(0xDB, 0x13)) {
            float dist = p.x - 2.0 * p.y;
            float psz = ps * sqrt(5.0);
            if (dist > psz / 2.0) return w1;
            vec3 r = mix(w3, w4, p.x + 0.5);
            if (dist < -psz / 2.0) return r;
            return mix(r, w1, (dist + psz / 2.0) / psz);
        }
        if (P(0xDB, 0x49) || P(0xEF, 0x6D)) {
            float dist = p.y - 2.0 * p.x;
            float psz = ps * sqrt(5.0);
            if (p.y - 2.0 * p.x > psz / 2.0) return w3;
            vec3 r = mix(w1, w4, p.x + 0.5);
            if (dist < -psz / 2.0) return r;
            return mix(r, w3, (dist + psz / 2.0) / psz);
        }
        if (P(0xBF, 0x8F) || P(0x7E, 0x0E)) {
            float dist = p.x + 2.0 * p.y;
            float psz = ps * sqrt(5.0);
            if (dist > 1.0 + psz / 2.0) return w4;
            vec3 r;
            if (dif(w0, w1) || dif(w0, w3)) r = mix(w1, w3, p.y - p.x + 0.5);
            else r = mix(mix(w1 * 0.375 + w0 * 0.25 + w3 * 0.375, w3, p.y * 2.0), w1, p.x * 2.0);
            if (dist < 1.0 - psz / 2.0) return r;
            return mix(r, w4, (dist + psz / 2.0 - 1.0) / psz);
        }
        if (P(0x7E, 0x2A) || P(0xEF, 0xAB)) {
            float dist = p.y + 2.0 * p.x;
            float psz = ps * sqrt(5.0);
            if (p.y + 2.0 * p.x > 1.0 + psz / 2.0) return w4;
            vec3 r;
            if (dif(w0, w1) || dif(w0, w3)) r = mix(w1, w3, p.y - p.x + 0.5);
            else r = mix(mix(w1 * 0.375 + w0 * 0.25 + w3 * 0.375, w3, p.y * 2.0), w1, p.x * 2.0);
            if (dist < 1.0 - psz / 2.0) return r;
            return mix(r, w4, (dist + psz / 2.0 - 1.0) / psz);
        }
        if (P(0x1B, 0x03) || P(0x4F, 0x43) || P(0x8B, 0x83) || P(0x6B, 0x43)) return mix(w4, w3, 0.5 - p.x);
        if (P(0x4B, 0x09) || P(0x8B, 0x89) || P(0x1F, 0x19) || P(0x3B, 0x19)) return mix(w4, w1, 0.5 - p.y);
        if (P(0xFB, 0x6A) || P(0x6F, 0x6E) || P(0x3F, 0x3E) || P(0xFB, 0xFA) || P(0xDF, 0xDE) || P(0xDF, 0x1E)) return mix(w4, w0, (1.0 - p.x - p.y) / 2.0);
        if (P(0x4F, 0x4B) || P(0x9F, 0x1B) || P(0x2F, 0x0B) || P(0xBE, 0x0A) || P(0xEE, 0x0A) || P(0x7E, 0x0A) || P(0xEB, 0x4B) || P(0x3B, 0x1B)) {
            float dist = p.x + p.y;
            if (dist > 0.5 + ps / 2.0) return w4;
            vec3 r;
            if (dif(w0, w1) || dif(w0, w3)) r = mix(w1, w3, p.y - p.x + 0.5);
            else r = mix(mix(w1 * 0.375 + w0 * 0.25 + w3 * 0.375, w3, p.y * 2.0), w1, p.x * 2.0);
            if (dist < 0.5 - ps / 2.0) return r;
            return mix(r, w4, (dist + ps / 2.0 - 0.5) / ps);
        }
        if (P(0x0B, 0x01)) return mix(mix(w4, w3, 0.5 - p.x), mix(w1, (w1 + w3) / 2.0, 0.5 - p.x), 0.5 - p.y);
        if (P(0x0B, 0x00)) return mix(mix(w4, w3, 0.5 - p.x), mix(w1, w0, 0.5 - p.x), 0.5 - p.y);
        float dist = p.x + p.y;
        if (dist > 0.5 + ps / 2.0) return w4;
        vec3 x0 = lin(base + ivec2(-q.x * 2, -q.y * 2));
        vec3 x1 = lin(base + ivec2(-q.x, -q.y * 2));
        vec3 x2 = lin(base + ivec2(0, -q.y * 2));
        vec3 x3 = lin(base + ivec2(q.x, -q.y * 2));
        vec3 x4 = lin(base + ivec2(-q.x * 2, -q.y));
        vec3 x5 = lin(base + ivec2(-q.x * 2, 0));
        vec3 x6 = lin(base + ivec2(-q.x * 2, q.y));
        if (dif(x0, w4)) pattern |= 1 << 8;
        if (dif(x1, w4)) pattern |= 1 << 9;
        if (dif(x2, w4)) pattern |= 1 << 10;
        if (dif(x3, w4)) pattern |= 1 << 11;
        if (dif(x4, w4)) pattern |= 1 << 12;
        if (dif(x5, w4)) pattern |= 1 << 13;
        if (dif(x6, w4)) pattern |= 1 << 14;
        int bias = -7;
        for (int k = 0; k < 15; k++) bias += (pattern >> k) & 1;
        if (bias <= 0) {
            vec3 r = mix(w1, w3, p.y - p.x + 0.5);
            if (dist < 0.5 - ps / 2.0) return r;
            return mix(r, w4, (dist + ps / 2.0 - 0.5) / ps);
        }
        return w4;
    }
    void main() {
        setup();
        o_color = vec4(pow(max(scale_omni(), vec3(0.0)), vec3(1.0 / GAMMA)), 1.0);
    }
);

static const char *const bodies[3] = { xbr_source, hq2x_source, omni_source };   /* oracles_sdl_filter_index() 5, 6, 7 */

typedef struct { GLuint program; GLint view, tex; int tried; } GpuProgram;
static GpuProgram programs[3];
static int ready;          /* 0: not tried yet, 1: usable, -1: not usable, the CPU's filters serve */
static unsigned checked;   /* the frames whose GL errors are looked at */

#define GPU_TEXTURE "oracles.gpu.texture"
#define GPU_FBO "oracles.gpu.fbo"
#define GPU_KEY "oracles.gpu.key"

static void say(const char *what, const char *detail)
{
    char line[220];
    snprintf(line, sizeof line, "gpu filters: %s%s%.150s", what, detail && detail[0] ? ": " : "", detail ? detail : "");
    for (char *c = line; *c; c++)
        if (*c == '\n' || *c == '\r') *c = ' ';
    oracles_switch_step(line);
}

static int gpu_init(void)
{
    if (ready) return ready > 0;
    if (!SDL_GL_GetCurrentContext()) return 0;   /* not decided: asked again at the next frame */
    ready = -1;
    if (!load_functions()) { say("GL functions missing, the CPU serves", NULL); return 0; }
    const char *version = (const char *)gl_GetString(GL_VERSION);
    int major = 0;
    if (!version || sscanf(version, "OpenGL ES %d", &major) != 1 || major < 3) {
        say("not OpenGL ES 3, the CPU serves", version);
        return 0;
    }
    const char *renderer = (const char *)gl_GetString(GL_RENDERER);
    char line[160];
    snprintf(line, sizeof line, "%.60s, %.60s", version, renderer ? renderer : "?");
    say("on", line);
    ready = 1;
    return 1;
}

static GLuint compile(GLenum type, const char *const *sources, GLsizei count, char *log, size_t capacity)
{
    const GLuint shader = gl_CreateShader(type);
    if (!shader) return 0;
    gl_ShaderSource(shader, count, sources, NULL);
    gl_CompileShader(shader);
    GLint ok = 0;
    gl_GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLsizei n = 0;
        gl_GetShaderInfoLog(shader, (GLsizei)capacity - 1, &n, log);
        log[n > 0 && (size_t)n < capacity ? n : 0] = 0;
        gl_DeleteShader(shader);
        return 0;
    }
    return shader;
}

static int gpu_program(int index)
{
    GpuProgram *p = &programs[index];
    if (p->tried) return p->program != 0;
    p->tried = 1;
    say("building", index == 0 ? "xbr" : index == 1 ? "hq2x" : "omniscale");
    char log[256] = "";
    const char *vertex[2] = { "", vertex_source };
    const char *fragment[3] = { "#version 300 es\n", common_source, bodies[index] };
    const GLuint vs = compile(GL_VERTEX_SHADER, vertex + 1, 1, log, sizeof log);
    const GLuint fs = vs ? compile(GL_FRAGMENT_SHADER, fragment, 3, log, sizeof log) : 0;
    if (!vs || !fs) {
        say(vs ? "a fragment shader does not build" : "the vertex shader does not build", log);
        if (vs) gl_DeleteShader(vs);
        return 0;
    }
    const GLuint program = gl_CreateProgram();
    gl_AttachShader(program, vs);
    gl_AttachShader(program, fs);
    gl_LinkProgram(program);
    gl_DeleteShader(vs);
    gl_DeleteShader(fs);
    GLint ok = 0;
    gl_GetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLsizei n = 0;
        gl_GetProgramInfoLog(program, (GLsizei)sizeof log - 1, &n, log);
        log[n > 0 && (size_t)n < sizeof log ? n : 0] = 0;
        say("a program does not link", log);
        return 0;
    }
    p->program = program;
    p->view = gl_GetUniformLocation(program, "u_view");
    p->tex = gl_GetUniformLocation(program, "u_tex");
    say("built", index == 0 ? "xbr" : index == 1 ? "hq2x" : "omniscale");
    return 1;
}

typedef struct {
    GLint framebuffer, program, active, attrib[8];
    GLboolean blend, scissor, depth, stencil, cull;
} Saved;

static void save(Saved *s)
{
    gl_GetIntegerv(GL_FRAMEBUFFER_BINDING, &s->framebuffer);
    gl_GetIntegerv(GL_CURRENT_PROGRAM, &s->program);
    gl_GetIntegerv(GL_ACTIVE_TEXTURE, &s->active);
    s->blend = gl_IsEnabled(GL_BLEND);
    s->scissor = gl_IsEnabled(GL_SCISSOR_TEST);
    s->depth = gl_IsEnabled(GL_DEPTH_TEST);
    s->stencil = gl_IsEnabled(GL_STENCIL_TEST);
    s->cull = gl_IsEnabled(GL_CULL_FACE);
    for (GLuint i = 0; i < 8; i++) {
        s->attrib[i] = 0;
        gl_GetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &s->attrib[i]);
    }
}

/* What SDL does not take as changed after SDL_FlushRenderer: the framebuffer, the program and unit it will find, the
 * switches this pass turns off, the attribute arrays. */
static void restore(const Saved *s)
{
    gl_BindFramebuffer(GL_FRAMEBUFFER, (GLuint)s->framebuffer);
    gl_UseProgram((GLuint)s->program);
    gl_ActiveTexture((GLenum)s->active);
    if (s->blend) gl_Enable(GL_BLEND);
    if (s->scissor) gl_Enable(GL_SCISSOR_TEST);
    if (s->depth) gl_Enable(GL_DEPTH_TEST);
    if (s->stencil) gl_Enable(GL_STENCIL_TEST);
    if (s->cull) gl_Enable(GL_CULL_FACE);
    for (GLuint i = 0; i < 8; i++)
        if (s->attrib[i]) gl_EnableVertexAttribArray(i);
}

SDL_Texture *oracles_switch_gpu_filtered(SDL_Renderer *renderer, SDL_Texture *frame, const SDL_FRect *part, int frame_w, int frame_h)
{
    const int kind = oracles_sdl_filter_index();
    if (ready < 0 || kind < 5 || kind > 7 || !renderer || !frame || frame_w <= 0 || frame_h <= 0) return NULL;
    SDL_FRect area;
    if (!SDL_GetRenderLogicalPresentationRect(renderer, &area)) return NULL;
    const int sw = (int)SDL_lroundf(area.w), sh = (int)SDL_lroundf(area.h);
    const float src_x = part ? part->x : 0.0f, src_y = part ? part->y : 0.0f;
    const float src_w = part ? part->w : (float)frame_w, src_h = part ? part->h : (float)frame_h;
    /* HQ2x only looks at which quadrant of its texel a pixel is in: at twice the size of the picture, drawn nearest, it is the same
     * picture.  xBR and OmniScale are computed at half the screen size and stretched smoothly: a quarter of the pixels. */
    if (sw < 1 || sh < 1 || src_w < 1.0f || src_h < 1.0f) return NULL;
    int w = (sw + 1) / 2;
    int h = (sh + 1) / 2;
    if (w > sw) w = sw;
    if (h > sh) h = sh;
    if (w < 1 || h < 1 || w > 4096 || h > 4096 || (long)w * (long)h > 2400000L || src_w < 1.0f || src_h < 1.0f) return NULL;
    const SDL_PropertiesID props = SDL_GetRendererProperties(renderer);
    if (!props) return NULL;
    const GLuint frame_gl = (GLuint)SDL_GetNumberProperty(SDL_GetTextureProperties(frame), SDL_PROP_TEXTURE_OPENGLES2_TEXTURE_NUMBER, 0);
    if (!frame_gl) { ready = -1; say("the picture's texture has no GL name, the CPU serves", NULL); return NULL; }
    if (!SDL_GL_GetCurrentContext()) return NULL;
    if (!gpu_init() || !gpu_program(kind - 5)) return NULL;

    SDL_Texture *target = SDL_GetPointerProperty(props, GPU_TEXTURE, NULL);
    GLuint fbo = (GLuint)SDL_GetNumberProperty(props, GPU_FBO, 0);
    const Sint64 key = (Sint64)w | (Sint64)h << 16 | (Sint64)kind << 32;
    SDL_FlushRenderer(renderer);   /* what is queued goes out first; SDL takes its GL state as changed from here */
    Saved saved;
    save(&saved);

    if (!target || !fbo || SDL_GetNumberProperty(props, GPU_KEY, 0) != key) {
        if (target) SDL_DestroyTexture(target);
        if (fbo) gl_DeleteFramebuffers(1, &fbo);
        fbo = 0;
        SDL_SetPointerProperty(props, GPU_TEXTURE, NULL);
        SDL_SetNumberProperty(props, GPU_FBO, 0);
        SDL_SetNumberProperty(props, GPU_KEY, 0);
        target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h);
        const GLuint target_gl = target ? (GLuint)SDL_GetNumberProperty(SDL_GetTextureProperties(target), SDL_PROP_TEXTURE_OPENGLES2_TEXTURE_NUMBER, 0) : 0;
        if (!target_gl) {
            say("no texture to draw into, the CPU serves", SDL_GetError());
            if (target) SDL_DestroyTexture(target);
            ready = -1;
            restore(&saved);
            return NULL;
        }
        SDL_SetTextureScaleMode(target, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(target, SDL_BLENDMODE_NONE);
        gl_GenFramebuffers(1, &fbo);
        gl_BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl_FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target_gl, 0);
        if (gl_CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            say("the framebuffer is incomplete, the CPU serves", NULL);
            gl_BindFramebuffer(GL_FRAMEBUFFER, (GLuint)saved.framebuffer);
            gl_DeleteFramebuffers(1, &fbo);
            SDL_DestroyTexture(target);
            ready = -1;
            restore(&saved);
            return NULL;
        }
        SDL_SetPointerProperty(props, GPU_TEXTURE, target);
        SDL_SetNumberProperty(props, GPU_FBO, fbo);
        SDL_SetNumberProperty(props, GPU_KEY, key);
    }

    const GpuProgram *p = &programs[kind - 5];
    gl_GetError();   /* what SDL left, not this pass's */
    gl_BindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl_Viewport(0, 0, w, h);
    gl_Disable(GL_BLEND);
    gl_Disable(GL_SCISSOR_TEST);
    gl_Disable(GL_DEPTH_TEST);
    gl_Disable(GL_STENCIL_TEST);
    gl_Disable(GL_CULL_FACE);
    for (GLuint i = 0; i < 8; i++)
        if (saved.attrib[i]) gl_DisableVertexAttribArray(i);
    gl_UseProgram(p->program);
    gl_ActiveTexture(GL_TEXTURE0);
    gl_BindTexture(GL_TEXTURE_2D, frame_gl);
    gl_Uniform1i(p->tex, 0);
    gl_Uniform4f(p->view, src_x, src_y, (float)w / src_w, (float)h / src_h);
    static int announced[3];
    const int first = !announced[kind - 5];
    if (first) { announced[kind - 5] = 1; say("first draw", kind == 5 ? "xbr" : kind == 6 ? "hq2x" : "omniscale"); }
    gl_DrawArrays(GL_TRIANGLES, 0, 3);
    if (first) say("first draw issued", NULL);
    GLenum error = 0;
    if (checked < 300) { checked++; error = gl_GetError(); }
    restore(&saved);
    if (error) {
        char code[32];
        snprintf(code, sizeof code, "GL error 0x%x", (unsigned)error);
        say("the pass failed, the CPU serves", code);
        ready = -1;
        return NULL;
    }
    return target;
}

#endif
