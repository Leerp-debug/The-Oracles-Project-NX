/* Switch only: Scanlines, CRT and LCD for a device with no GPU renderer.  Each is a mask the size of the picture, drawn
 * over it multiplying the colours (SDL_BLENDMODE_MUL) with the usual renderer; xBR, HQ2x and OmniScale are not offered
 * (sdl_filter.c).  The mask is made once, and again when the filter, the picture's size or the frame's size change; it
 * is kept in the renderer's own properties, so it goes with the renderer. */
#ifdef __SWITCH__

#include "sdl_filter.h"

#include <math.h>
#include <string.h>

#define MASK_TEXTURE "oracles.mask.texture"
#define MASK_KEY "oracles.mask.key"

int oracles_switch_mask_for(const char *name)
{
    return name && (!strcmp(name, "scanlines") || !strcmp(name, "crt") || !strcmp(name, "lcd") || !strcmp(name, "xbr") || !strcmp(name, "hq2x") || !strcmp(name, "omniscale"));
}

static Uint32 byte_of(float v)
{
    return (Uint32)(v <= 0.0f ? 0.0f : v >= 1.0f ? 255.0f : v * 255.0f + 0.5f);
}

static void paint(Uint32 *out, int w, int h, int fw, int fh, int kind)
{
    for (int y = 0; y < h; y++) {
        const float gy = (float)y * (float)fh / (float)h;
        const float dy = fabsf(gy - floorf(gy) - 0.5f) * 2.0f;   /* 0 at the middle of a game pixel, 1 at its edge */
        const float ny = ((float)y / (float)h - 0.5f) * 2.0f;
        for (int x = 0; x < w; x++) {
            const float gx = (float)x * (float)fw / (float)w;
            const float dx = fabsf(gx - floorf(gx) - 0.5f) * 2.0f;
            float r, g, b;
            if (kind == 1) {   /* scanlines */
                r = g = b = 1.0f - 0.45f * dy * dy;
            } else if (kind == 3) {   /* lcd: the grid between the game's pixels */
                const float e = dx > dy ? dx : dy, e2 = e * e;
                r = g = b = 1.0f - 0.40f * e2 * e2;
            } else {   /* crt: scanlines, a colour triad and a soft vignette (no curve) */
                const float nx = ((float)x / (float)w - 0.5f) * 2.0f;
                const float shade = (1.0f - 0.35f * dy * dy) * (1.0f - 0.12f * (nx * nx + ny * ny));
                const int c = x % 3;
                r = shade * (c == 0 ? 1.0f : 0.8f);
                g = shade * (c == 1 ? 1.0f : 0.8f);
                b = shade * (c == 2 ? 1.0f : 0.8f);
            }
            out[y * w + x] = 0xFF000000u | byte_of(r) << 16 | byte_of(g) << 8 | byte_of(b);
        }
    }
}

void oracles_switch_mask_draw(SDL_Renderer *renderer, int frame_w, int frame_h)
{
    const int kind = oracles_sdl_filter_index();   /* 1 scanlines, 2 crt, 3 lcd */
    SDL_FRect to;
    if (kind < 1 || kind > 3 || frame_w <= 0 || frame_h <= 0 || frame_w > 4095 || frame_h > 4095) return;
    /* Under 2 screen pixels a game pixel the rows and cells would only make moire. */
    if (!SDL_GetRenderLogicalPresentationRect(renderer, &to) || to.w < 2.0f * (float)frame_w || to.h < 2.0f * (float)frame_h) return;
    const int w = (int)SDL_lroundf(to.w), h = (int)SDL_lroundf(to.h);
    if (w > 65535 || h > 65535) return;
    const SDL_PropertiesID props = SDL_GetRendererProperties(renderer);
    if (!props) return;
    const Sint64 key = (Sint64)w | (Sint64)h << 16 | (Sint64)frame_w << 32 | (Sint64)frame_h << 44 | (Sint64)kind << 56;
    SDL_Texture *mask = SDL_GetPointerProperty(props, MASK_TEXTURE, NULL);
    if (SDL_GetNumberProperty(props, MASK_KEY, 0) != key) {
        if (mask) SDL_DestroyTexture(mask);
        mask = NULL;
        SDL_SetPointerProperty(props, MASK_TEXTURE, NULL);
        SDL_SetNumberProperty(props, MASK_KEY, key);   /* a mask that cannot be made is not tried again every frame */
        Uint32 *pixels = SDL_malloc((size_t)w * (size_t)h * sizeof *pixels);
        if (pixels) {
            paint(pixels, w, h, frame_w, frame_h, kind);
            mask = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
            if (mask && SDL_UpdateTexture(mask, NULL, pixels, w * (int)sizeof *pixels)) {
                SDL_SetTextureBlendMode(mask, SDL_BLENDMODE_MUL);
                SDL_SetTextureScaleMode(mask, SDL_SCALEMODE_NEAREST);
                SDL_SetPointerProperty(props, MASK_TEXTURE, mask);
            } else {
                if (mask) SDL_DestroyTexture(mask);
                mask = NULL;
            }
            SDL_free(pixels);
        }
    }
    if (!mask) return;
    SDL_RendererLogicalPresentation mode = SDL_LOGICAL_PRESENTATION_DISABLED;
    int logical_w = 0, logical_h = 0;
    SDL_GetRenderLogicalPresentation(renderer, &logical_w, &logical_h, &mode);
    SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);   /* the screen's pixels */
    const SDL_FRect dst = { SDL_floorf(to.x), SDL_floorf(to.y), (float)w, (float)h };
    SDL_RenderTexture(renderer, mask, NULL, &dst);
    SDL_SetRenderLogicalPresentation(renderer, logical_w, logical_h, mode);
}

#endif
