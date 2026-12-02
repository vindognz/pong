#ifndef GFX_H
#define GFX_H

#include <SDL3/SDL.h>
#include <stdbool.h>

/* Call after the GL context exists and GLAD has loaded */
bool gfx_init(float world_w, float world_h);
void gfx_shutdown(void);

/* Clears the window, sets up the letterboxed viewport, binds our program and quad. */
void gfx_begin_frame(SDL_Window *window);

void draw_rect(float x, float y, float w, float h, float r, float g, float b);
void draw_rect_a(float x, float y, float w, float h, float r, float g, float b, float a);

#endif