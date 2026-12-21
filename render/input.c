#include "input.h"
#include <SDL2/SDL.h>

int poll_input(Direction *out_dir) {
    *out_dir = DIR_NONE;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) return 1;
        if (e.type == SDL_KEYDOWN) {
            if (e.key.repeat) continue;
            switch (e.key.keysym.sym) {
                case SDLK_ESCAPE: return 1;
                case SDLK_UP:    *out_dir = DIR_UP;    break;
                case SDLK_DOWN:  *out_dir = DIR_DOWN;  break;
                case SDLK_LEFT:  *out_dir = DIR_LEFT;  break;
                case SDLK_RIGHT: *out_dir = DIR_RIGHT; break;
            }
        }
    }
    return 0;
}
