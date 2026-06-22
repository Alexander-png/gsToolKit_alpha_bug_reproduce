#ifndef SPRITE2D_H
#define SPRITE2D_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef SPRITE2D_MAX_TEXTURES
#define SPRITE2D_MAX_TEXTURES 16
#endif

typedef struct sprite2d_color {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} sprite2d_color_t;

int  sprite2d_init(void);
void sprite2d_shutdown(void);

void sprite2d_begin_frame(void);
void sprite2d_end_frame(void);

int  sprite2d_load_texture(const char *path, int *out_tex_id);
void sprite2d_free_texture(int tex_id);

void sprite2d_draw(int tex_id, float x, float y, float w, float h, int z, sprite2d_color_t color);

#ifdef __cplusplus
}
#endif

#endif
