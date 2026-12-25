#ifndef RENDER_H
#define RENDER_H

#include "../core/state.h"
#include "../core/maze.h"

/* Type opaque : le noyau n'a pas besoin de connaître SDL_Renderer. */
typedef struct RenderContext RenderContext;

RenderContext *render_init(const Maze *maze, int cell_size);
void render_destroy(RenderContext *ctx);

/* Dessine les murs, les pastilles, Pac-Man et les fantômes d'une image.
 * Appelée uniquement depuis game/main.c; sim/ et tests/ ne lient pas ce fichier. */
void render_frame(RenderContext *ctx, const Maze *maze, const State *st);
void render_game_over(RenderContext *ctx);
void render_game_won(RenderContext *ctx, int score);

#endif /* Fin de garde RENDER_H. */
