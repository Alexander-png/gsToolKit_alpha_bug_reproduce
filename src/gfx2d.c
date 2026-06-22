#include "gfx2d.h"

#include <gsKit.h>
#include <dmaKit.h>
#include <gsToolkit.h>
#include <string.h>
#include <stdlib.h>
#include "log.h"

typedef struct texture_slot {
    int used;
    GSTEXTURE tex;
} texture_slot_t;

static GSGLOBAL *g_gs;
static texture_slot_t g_textures[SPRITE2D_MAX_TEXTURES];
static u64 g_clear_color = GS_SETREG_RGBAQ(0xFF, 0xFF, 0xFF, 0x80, 0x00);

static u64 sprite2d_make_rgbaq(sprite2d_color_t color)
{
    return GS_SETREG_RGBAQ(color.r, color.g, color.b, color.a, 0x00);
}

int sprite2d_init(void)
{
    g_gs = gsKit_init_global();
    if (!g_gs)
        return -1;

    g_gs->PSM  = GS_PSM_CT32;
    g_gs->Mode = gsKit_check_rom();
    g_gs->Height = (g_gs->Mode == GS_MODE_PAL) ? 512 : 448;

    dmaKit_init(D_CTRL_RELE_OFF,
                D_CTRL_MFD_OFF,
                D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF,
                D_CTRL_RCYC_8,
                1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsKit_init_screen(g_gs);
    g_gs->PrimAlphaEnable = GS_SETTING_ON;
    gsKit_set_primalpha(g_gs, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);

    gsKit_mode_switch(g_gs, GS_ONESHOT);

    memset(g_textures, 0, sizeof(g_textures));
    return 0;
}

void sprite2d_shutdown(void)
{
    int i;

    if (!g_gs)
        return;

    for (i = 0; i < SPRITE2D_MAX_TEXTURES; ++i) {
        if (g_textures[i].used)
            sprite2d_free_texture(i);
    }

    g_gs = NULL;
}

void sprite2d_begin_frame(void)
{
    int old_alpha;

    if (!g_gs)
        return;

    old_alpha = g_gs->PrimAlphaEnable;
    g_gs->PrimAlphaEnable = GS_SETTING_OFF;
    gsKit_clear(g_gs, g_clear_color);
    g_gs->PrimAlphaEnable = old_alpha;
}

void sprite2d_end_frame(void)
{
    if (!g_gs)
        return;

    gsKit_queue_exec(g_gs);
    gsKit_sync_flip(g_gs);
}

int sprite2d_load_texture(const char *path, int *out_tex_id)
{
    int i;

    if (!g_gs || !path || !out_tex_id)
        return -1;

    *out_tex_id = -1;

    for (i = 0; i < SPRITE2D_MAX_TEXTURES; ++i) {
        if (!g_textures[i].used) {
            memset(&g_textures[i].tex, 0, sizeof(GSTEXTURE));

            if (gsKit_texture_png(g_gs, &g_textures[i].tex, (char*)path) < 0)
                return -1;

            LOGLN("path:                = %s", path);
            LOGLN("tex.Width            = %d", g_textures[i].tex.Width);
            LOGLN("tex.Height           = %d", g_textures[i].tex.Height);
            LOGLN("tex.PSM              = %d", g_textures[i].tex.PSM);
            LOGLN("tex.TBW              = %d", g_textures[i].tex.TBW);
            LOGLN("tex.Filter           = %d", g_textures[i].tex.Filter);
            LOGLN("tex.Vram             = 0x%08X", g_textures[i].tex.Vram);
            LOGLN("tex.VramClut         = 0x%08X", g_textures[i].tex.VramClut);
            LOGLN("tex.ClutPSM          = %d", g_textures[i].tex.ClutPSM);
            LOGLN("tex.ClutStorageMode  = %d", g_textures[i].tex.ClutStorageMode);
            LOGLN("tex.Delayed          = %d", g_textures[i].tex.Delayed);
            LOGLN("tex.Mem              = %p", g_textures[i].tex.Mem);
            LOGLN("tex.Clut             = %p", g_textures[i].tex.Clut);

            g_textures[i].used = 1;
            *out_tex_id = i;

            return 0;
        }
    }

    return -1;
}

void sprite2d_free_texture(int tex_id)
{
    GSTEXTURE *tex;

    if (!g_gs
        || tex_id < 0
        || tex_id >= SPRITE2D_MAX_TEXTURES
        || !g_textures[tex_id].used)
        return;

    tex = &g_textures[tex_id].tex;

    if (tex->Mem) {
        free(tex->Mem);
        tex->Mem = NULL;
    }

    if (tex->Clut) {
        free(tex->Clut);
        tex->Clut = NULL;
    }

    tex->Vram = 0;
    tex->VramClut = 0;
    memset(tex, 0, sizeof(*tex));
    g_textures[tex_id].used = 0;
}

void sprite2d_draw(int tex_id, float x, float y, float w, float h, int z, sprite2d_color_t color)
{
    GSTEXTURE *tex;
    float u0, v0, u1, v1;
    u64 rgbaq;

    if (!g_gs)
        return;

    if (tex_id < 0 || tex_id >= SPRITE2D_MAX_TEXTURES || !g_textures[tex_id].used)
        return;

    if (w == 0.0f || h == 0.0f)
        return;

    tex = &g_textures[tex_id].tex;

    u0 = 0.0f;
    v0 = 0.0f;
    u1 = (float)tex->Width;
    v1 = (float)tex->Height;

    rgbaq = sprite2d_make_rgbaq(color);

    gsKit_prim_quad_texture_3d(
        g_gs,
        tex,
        x,     y,     (float)z, u0, v0,
        x + w, y,     (float)z, u1, v0,
        x,     y + h, (float)z, u0, v1,
        x + w, y + h, (float)z, u1, v1,
        rgbaq
    );
}