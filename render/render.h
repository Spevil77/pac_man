#ifndef RENDER_H
#define RENDER_H

#include "../core/state.h"
#include "../core/maze.h"

/* Opaque handle so core/ never needs to know an SDL_Renderer exists. */
typedef struct RenderContext RenderContext;

RenderContext *render_init(const Maze *maze, int cell_size);
void render_destroy(RenderContext *ctx);

/* Draws walls, pellets, pac, and ghosts for one frame. Called from game/main.c
 * only -- sim/ and tests/ never link this file. */
void render_frame(RenderContext *ctx, const Maze *maze, const State *st);
void render_game_over(RenderContext *ctx);

#endif /* RENDER_H */
