#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "audio.h"
#include "game.h"
#include "gfx.h"

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    SDL_Window *window = SDL_CreateWindow("Pong", WIN_W, WIN_H, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GLContext ctx = SDL_GL_CreateContext(window);
    if (!ctx) {
        fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return 1;
    }

    if (!gladLoadGLLoader((GLADloadproc) SDL_GL_GetProcAddress)) {
        fprintf(stderr, "Failed to load GL functions\n");
        return 1;
    }

    SDL_GL_SetSwapInterval(1); /* vsync */

    printf("GL version: %s\n", (const char *) glGetString(GL_VERSION));

    if (!gfx_init(WIN_W, WIN_H)) {
        return 1;
    }

    if (!audio_init()) {
        return 1;
    }

    srand((unsigned) time(NULL));

    Game game;
    game_init(&game);

    Uint64 last = SDL_GetTicksNS();
    int running = 1;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = 0;
            }

            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                if (e.key.key == SDLK_ESCAPE) {
                    running = 0;
                }

                if (e.key.key == SDLK_P || e.key.key == SDLK_SPACE) {
                    game.paused = !game.paused;
                }

                if (game.winner && (e.key.key == SDLK_R || e.key.key == SDLK_RETURN)) {
                    game_restart(&game);
                }
            }
        }

        Uint64 now = SDL_GetTicksNS();
        float dt = (float) (now - last) / 1000000000.0f;
        last = now;

        const bool *keys = SDL_GetKeyboardState(NULL);
        Input in = {
            .left  = keys[SDL_SCANCODE_W]  - keys[SDL_SCANCODE_S],
            .right = keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_DOWN],
        };

        game_update(&game, dt, in);

        gfx_begin_frame(window);
        game_render(&game);
        SDL_GL_SwapWindow(window);
    }

    gfx_shutdown();

    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(window);
    audio_shutdown();
    SDL_Quit();
    return 0;
}