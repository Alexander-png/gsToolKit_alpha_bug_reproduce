#include <stdio.h>
#include "gfx2d.h"
#include "log.h"

int main(int argc, char *argv[])
{
    log_init();
    log_enable_screen(0);

    int tex_id;
    sprite2d_color_t white = { 0x80, 0x80, 0x80, 0x80 };
    sprite2d_color_t semi_transparent = { 0x80, 0x80, 0x80, 0x80 };

    (void)argc;
    (void)argv;

    if (sprite2d_init() < 0) {
        printf("sprite2d_init failed\n");
        return 1;
    }

    if (sprite2d_load_texture("host:PS2.png", &tex_id) < 0) {
        printf("sprite2d_load_texture failed\n");
        sprite2d_shutdown();
        return 1;
    }

    int alpha_dir = 1;

    for (;;) {
        sprite2d_begin_frame();

        sprite2d_draw(
            tex_id,
            224.0f, 144.0f,   /* x, y */
            183.0f, 300.0f,   /* w, h */
            0,                /* z */
            white
        );

        sprite2d_draw(
            tex_id,
            304.0f, 144.0f,   /* x, y */
            183.0f, 300.0f,   /* w, h */
            0,                /* z */
            semi_transparent
        );

        sprite2d_end_frame();

        if (alpha_dir > 0) {
            if (semi_transparent.a < 0x80)
                semi_transparent.a++;
            else
                alpha_dir = -1;
        } else {
            if (semi_transparent.a > 0x00)
                semi_transparent.a--;
            else
                alpha_dir = 1;
        }
    }

    sprite2d_free_texture(tex_id);
    sprite2d_shutdown();
    return 0;
}