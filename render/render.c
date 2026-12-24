#include "render.h"
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <string.h>

typedef struct RenderContext
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    int cell_size;
} RenderContext;

/* une couleur par fantome */
static const SDL_Color ghost_colors[MAX_GHOSTS] = {
    {255, 0, 0, 255},     /* fantome 0 : rouge */
    {255, 184, 255, 255}, /* fantome 1 : rose */
    {0, 255, 255, 255},   /* fantome 2 : cyan */
    {255, 184, 82, 255}   /* fantome 3 : orange */
};

RenderContext *render_init(const Maze *maze, int cell_size)
{
    RenderContext *ctx = malloc(sizeof(RenderContext));
    if (!ctx)
        return NULL;

    ctx->cell_size = cell_size;
    ctx->window = NULL;
    ctx->renderer = NULL;

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        free(ctx);
        return NULL;
    }
    ctx->window = SDL_CreateWindow("Pac-Man Adversarial Ghosts",
                                   SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   maze->width * cell_size, maze->height * cell_size, SDL_WINDOW_SHOWN);
    if (!ctx->window)
    {
        SDL_Quit();
        free(ctx);
        return NULL;
    }
    ctx->renderer = SDL_CreateRenderer(ctx->window, -1, SDL_RENDERER_ACCELERATED);
    if (!ctx->renderer)
    {
        SDL_DestroyWindow(ctx->window);
        SDL_Quit();
        free(ctx);
        return NULL;
    }
    return ctx;
}

void render_destroy(RenderContext *ctx)
{
    if (!ctx)
        return;
    SDL_DestroyRenderer(ctx->renderer);
    SDL_DestroyWindow(ctx->window);
    SDL_Quit();
    free(ctx);
}

void render_frame(RenderContext *ctx, const Maze *maze, const State *st)
{
    if (!ctx || !ctx->renderer || !maze || !st)
        return;

    SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 0, 255);
    SDL_RenderClear(ctx->renderer);

    for (uint16_t tile = 0; tile < maze->n_tiles; tile++)
    {
        uint8_t x;
        uint8_t y;
        tile_xy(maze, tile, &x, &y);
        SDL_Rect cell = {
            x * ctx->cell_size,
            y * ctx->cell_size,
            ctx->cell_size,
            ctx->cell_size};

        if (maze->is_wall[tile])
        {
            SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 255, 255);
            SDL_RenderFillRect(ctx->renderer, &cell);
        }
        else if (st->pellets[tile])
        {
            SDL_SetRenderDrawColor(ctx->renderer, 255, 255, 255, 255);
            SDL_Rect dot = {
                x * ctx->cell_size + ctx->cell_size / 2 - 2,
                y * ctx->cell_size + ctx->cell_size / 2 - 2,
                4, 4};
            SDL_RenderFillRect(ctx->renderer, &dot);
        }
    }

    uint8_t pac_x;
    uint8_t pac_y;
    tile_xy(maze, st->pac_pos, &pac_x, &pac_y);
    if (!st->pac_dead)
    {
        SDL_SetRenderDrawColor(ctx->renderer, 255, 255, 0, 255);
        SDL_Rect pac = {
            pac_x * ctx->cell_size + 4,
            pac_y * ctx->cell_size + 4,
            ctx->cell_size - 8,
            ctx->cell_size - 8};
        SDL_RenderFillRect(ctx->renderer, &pac);
    }

    for (uint8_t ghost = 0; ghost < st->n_ghosts; ghost++)
    {
        uint8_t ghost_x;
        uint8_t ghost_y;
        tile_xy(maze, st->ghost_pos[ghost], &ghost_x, &ghost_y);

        SDL_Color color = ghost_colors[ghost];
        SDL_SetRenderDrawColor(ctx->renderer, color.r, color.g, color.b, color.a);
        SDL_Rect ghost_rect = {
            ghost_x * ctx->cell_size + 6,
            ghost_y * ctx->cell_size + 6,
            ctx->cell_size - 12,
            ctx->cell_size - 12};
        SDL_RenderFillRect(ctx->renderer, &ghost_rect);
    }

    SDL_RenderPresent(ctx->renderer);
}

static const uint8_t *glyph_rows(char letter)
{
    static const uint8_t y[] = {17, 17, 10, 4, 4, 4, 4};
    static const uint8_t o[] = {14, 17, 17, 17, 17, 17, 14};
    static const uint8_t u[] = {17, 17, 17, 17, 17, 17, 14};
    static const uint8_t l[] = {16, 16, 16, 16, 16, 16, 31};
    static const uint8_t s[] = {15, 16, 16, 14, 1, 1, 30};
    static const uint8_t t[] = {31, 4, 4, 4, 4, 4, 4};
    static const uint8_t p[] = {30, 17, 17, 30, 16, 16, 16};
    static const uint8_t r[] = {30, 17, 17, 30, 20, 18, 17};
    static const uint8_t e[] = {31, 16, 16, 30, 16, 16, 31};
    static const uint8_t a[] = {14, 17, 17, 31, 17, 17, 17};
    static const uint8_t n[] = {17, 25, 21, 19, 17, 17, 17};
    static const uint8_t i[] = {31, 4, 4, 4, 4, 4, 31};
    static const uint8_t g[] = {14, 17, 16, 23, 17, 17, 14};
    static const uint8_t h[] = {17, 17, 17, 31, 17, 17, 17};

    switch (letter)
    {
    case 'Y':
        return y;
    case 'O':
        return o;
    case 'U':
        return u;
    case 'L':
        return l;
    case 'S':
        return s;
    case 'T':
        return t;
    case 'P':
        return p;
    case 'R':
        return r;
    case 'E':
        return e;
    case 'A':
        return a;
    case 'N':
        return n;
    case 'I':
        return i;
    case 'G':
        return g;
    case 'H':
        return h;
    default:
        return NULL;
    }
}

static void draw_centered_text(RenderContext *ctx, const char *text, int y,
                               int scale, SDL_Color color, int width)
{
    int text_width = (int)strlen(text) * 6 * scale - scale;
    int x = (width - text_width) / 2;
    SDL_SetRenderDrawColor(ctx->renderer, color.r, color.g, color.b, color.a);

    for (const char *letter = text; *letter; letter++, x += 6 * scale)
    {
        const uint8_t *rows = glyph_rows(*letter);
        if (!rows)
            continue;
        for (int row = 0; row < 7; row++)
        {
            for (int col = 0; col < 5; col++)
            {
                if (rows[row] & (1u << (4 - col)))
                {
                    SDL_Rect pixel = {x + col * scale, y + row * scale,
                                      scale, scale};
                    SDL_RenderFillRect(ctx->renderer, &pixel);
                }
            }
        }
    }
}

void render_game_over(RenderContext *ctx)
{
    if (!ctx || !ctx->renderer)
        return;

    const char *title = "YOU LOST";
    const char *prompt = "PRESS ANYTHING TO RETY";
    int width;
    int height;
    if (SDL_GetRendererOutputSize(ctx->renderer, &width, &height) != 0)
        return;

    int scale = width / ((int)strlen(prompt) * 6);
    if (scale > 6)
        scale = 6;
    if (scale < 1)
        scale = 1;
    int block_height = 16 * scale;
    int top = (height - block_height) / 2;

    SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 0, 255);
    SDL_RenderClear(ctx->renderer);
    draw_centered_text(ctx, title, top, scale, (SDL_Color){255, 40, 40, 255}, width);
    draw_centered_text(ctx, prompt, top + 9 * scale,
                       scale, (SDL_Color){255, 255, 255, 255}, width);
    SDL_RenderPresent(ctx->renderer);
}
