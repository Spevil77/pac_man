#include "render.h"
#include <SDL2/SDL.h>
#include <stdlib.h>

typedef struct RenderContext {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    int           cell_size;
} RenderContext;

/* une couleur par fantome */
static const SDL_Color ghost_colors[MAX_GHOSTS] = {
    {255,   0,   0, 255},  /* fantome 0 : rouge */
    {255, 184, 255, 255},  /* fantome 1 : rose */
    {  0, 255, 255, 255},  /* fantome 2 : cyan */
    {255, 184,  82, 255}   /* fantome 3 : orange */
};

RenderContext *render_init(const Maze *maze, int cell_size) {
    RenderContext *ctx = malloc(sizeof(RenderContext));
    if (!ctx) return NULL;

    ctx->cell_size = cell_size;
    ctx->window = NULL;
    ctx->renderer = NULL;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        free(ctx);
        return NULL;
    }
    ctx->window = SDL_CreateWindow("Pac-Man Adversarial Ghosts",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        maze->width * cell_size, maze->height * cell_size, SDL_WINDOW_SHOWN);
    if (!ctx->window) {
        SDL_Quit();
        free(ctx);
        return NULL;
    }
    ctx->renderer = SDL_CreateRenderer(ctx->window, -1, SDL_RENDERER_ACCELERATED);
    if (!ctx->renderer) {
        SDL_DestroyWindow(ctx->window);
        SDL_Quit();
        free(ctx);
        return NULL;
    }
    return ctx;
}

void render_destroy(RenderContext *ctx) {
    if (!ctx) return;
    SDL_DestroyRenderer(ctx->renderer);
    SDL_DestroyWindow(ctx->window);
    SDL_Quit();
    free(ctx);
}

void render_frame(RenderContext *ctx, const Maze *maze, const State *st) {
    if (!ctx || !ctx->renderer || !maze || !st) return;

    SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 0, 255);
    SDL_RenderClear(ctx->renderer);

    for (uint16_t tile = 0; tile < maze->n_tiles; tile++) {
        uint8_t x;
        uint8_t y;
        tile_xy(maze, tile, &x, &y);
        SDL_Rect cell = {
            x * ctx->cell_size,
            y * ctx->cell_size,
            ctx->cell_size,
            ctx->cell_size
        };

        if (maze->is_wall[tile]) {
            SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 255, 255);
            SDL_RenderFillRect(ctx->renderer, &cell);
        } else if (st->pellets[tile]) {
            SDL_SetRenderDrawColor(ctx->renderer, 255, 255, 255, 255);
            SDL_Rect dot = {
                x * ctx->cell_size + ctx->cell_size / 2 - 2,
                y * ctx->cell_size + ctx->cell_size / 2 - 2,
                4, 4
            };
            SDL_RenderFillRect(ctx->renderer, &dot);
        }
    }

    uint8_t pac_x;
    uint8_t pac_y;
    tile_xy(maze, st->pac_pos, &pac_x, &pac_y);
    if (!st->pac_dead) {
        SDL_SetRenderDrawColor(ctx->renderer, 255, 255, 0, 255);
        SDL_Rect pac = {
            pac_x * ctx->cell_size + 4,
            pac_y * ctx->cell_size + 4,
            ctx->cell_size - 8,
            ctx->cell_size - 8
        };
        SDL_RenderFillRect(ctx->renderer, &pac);
    }

    for (uint8_t ghost = 0; ghost < st->n_ghosts; ghost++) {
        uint8_t ghost_x;
        uint8_t ghost_y;
        tile_xy(maze, st->ghost_pos[ghost], &ghost_x, &ghost_y);

        SDL_Color color = ghost_colors[ghost];
        SDL_SetRenderDrawColor(ctx->renderer, color.r, color.g, color.b, color.a);
        SDL_Rect ghost_rect = {
            ghost_x * ctx->cell_size + 6,
            ghost_y * ctx->cell_size + 6,
            ctx->cell_size - 12,
            ctx->cell_size - 12
        };
        SDL_RenderFillRect(ctx->renderer, &ghost_rect);
    }

    SDL_RenderPresent(ctx->renderer);
}
