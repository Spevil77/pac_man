#include "render.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    SCREEN_WIDTH = 800,
    SCREEN_HEIGHT = 600,
    HUD_HEIGHT = 48,
    GAMEPLAY_HEIGHT = SCREEN_HEIGHT - HUD_HEIGHT
};

typedef struct RenderContext
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    int cell_size;
} RenderContext;

static const uint8_t *glyph_rows(char letter);
static void draw_centered_text(RenderContext *ctx, const char *text, int y,
                               int scale, SDL_Color color, int width);
static void draw_text_at(RenderContext *ctx, const char *text, int x, int y,
                         int scale, SDL_Color color);
static void draw_hud(RenderContext *ctx, const State *st);

/* Une couleur par fantôme. */
static const SDL_Color ghost_colors[MAX_GHOSTS] = {
    {255, 0, 0, 255},     /* Fantôme 0 : rouge. */
    {255, 184, 255, 255}, /* Fantôme 1 : rose. */
    {0, 255, 255, 255},   /* Fantôme 2 : cyan. */
    {255, 184, 82, 255}   /* Fantôme 3 : orange. */
};

RenderContext *render_init(const Maze *maze, int cell_size)
{
    RenderContext *ctx = malloc(sizeof(RenderContext));
    if (!ctx)
        return NULL;

    ctx->cell_size = cell_size;
    if (maze->width > 0 && maze->width * ctx->cell_size > SCREEN_WIDTH)
        ctx->cell_size = SCREEN_WIDTH / maze->width;
    ctx->window = NULL;
    ctx->renderer = NULL;

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        free(ctx);
        return NULL;
    }
    ctx->window = SDL_CreateWindow("Pac-Man Adversarial Ghosts",
                                   SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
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

    int map_width = maze->width * ctx->cell_size;
    int x_offset = (SCREEN_WIDTH - map_width) / 2;
    int map_height = maze->height * ctx->cell_size;
    int camera_max = map_height - GAMEPLAY_HEIGHT;
    if (camera_max < 0)
        camera_max = 0;
    int pac_center_y = (st->pac_pos / maze->width) * ctx->cell_size +
                       ctx->cell_size / 2;
    int camera_y = pac_center_y - GAMEPLAY_HEIGHT / 2;
    if (camera_y < 0)
        camera_y = 0;
    if (camera_y > camera_max)
        camera_y = camera_max;

    for (uint16_t tile = 0; tile < maze->n_tiles; tile++)
    {
        uint8_t x;
        uint8_t y;
        tile_xy(maze, tile, &x, &y);
        int screen_y = HUD_HEIGHT + y * ctx->cell_size - camera_y;
        if (screen_y + ctx->cell_size <= HUD_HEIGHT ||
            screen_y >= SCREEN_HEIGHT)
            continue;
        SDL_Rect cell = {
            x_offset + x * ctx->cell_size,
            screen_y,
            ctx->cell_size,
            ctx->cell_size};

        if (maze->is_wall[tile])
        {
            SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 255, 255);
            SDL_RenderFillRect(ctx->renderer, &cell);
        }
        else if (st->power_pellets[tile])
        {
            SDL_SetRenderDrawColor(ctx->renderer, 255, 255, 255, 255);
            int dot_size = 10;
            SDL_Rect dot = {
                x_offset + x * ctx->cell_size + (ctx->cell_size - dot_size) / 2,
                screen_y + (ctx->cell_size - dot_size) / 2,
                dot_size, dot_size};
            SDL_RenderFillRect(ctx->renderer, &dot);
        }
        else if (st->pellets[tile])
        {
            SDL_SetRenderDrawColor(ctx->renderer, 255, 255, 255, 255);
            SDL_Rect dot = {
                x_offset + x * ctx->cell_size + ctx->cell_size / 2 - 2,
                screen_y + ctx->cell_size / 2 - 2,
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
            x_offset + pac_x * ctx->cell_size + 4,
            HUD_HEIGHT + pac_y * ctx->cell_size - camera_y + 4,
            ctx->cell_size - 8,
            ctx->cell_size - 8};
        SDL_RenderFillRect(ctx->renderer, &pac);
    }

    for (uint8_t ghost = 0; ghost < st->n_ghosts; ghost++)
    {
        uint8_t ghost_x;
        uint8_t ghost_y;
        tile_xy(maze, st->ghost_pos[ghost], &ghost_x, &ghost_y);

        SDL_Color color = st->ghost_scared[ghost] > 0
                              ? (SDL_Color){0, 0, 255, 255}
                              : ghost_colors[ghost];
        SDL_SetRenderDrawColor(ctx->renderer, color.r, color.g, color.b, color.a);
        SDL_Rect ghost_rect = {
            x_offset + ghost_x * ctx->cell_size + 6,
            HUD_HEIGHT + ghost_y * ctx->cell_size - camera_y + 6,
            ctx->cell_size - 12,
            ctx->cell_size - 12};
        SDL_RenderFillRect(ctx->renderer, &ghost_rect);
    }

    draw_hud(ctx, st);
    SDL_RenderPresent(ctx->renderer);
}

static const uint8_t *glyph_rows(char letter)
{
    static const uint8_t c[] = {14, 17, 16, 16, 16, 17, 14};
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
    static const uint8_t x[] = {17, 17, 10, 4, 10, 17, 17};
    static const uint8_t w[] = {17, 17, 17, 21, 21, 21, 10};
    static const uint8_t digit_0[] = {14, 17, 19, 21, 25, 17, 14};
    static const uint8_t digit_1[] = {4, 12, 4, 4, 4, 4, 14};
    static const uint8_t digit_2[] = {14, 17, 1, 2, 4, 8, 31};
    static const uint8_t digit_3[] = {30, 1, 1, 14, 1, 1, 30};
    static const uint8_t digit_4[] = {2, 6, 10, 18, 31, 2, 2};
    static const uint8_t digit_5[] = {31, 16, 16, 30, 1, 1, 30};
    static const uint8_t digit_6[] = {14, 16, 16, 30, 17, 17, 14};
    static const uint8_t digit_7[] = {31, 1, 2, 4, 8, 8, 8};
    static const uint8_t digit_8[] = {14, 17, 17, 14, 17, 17, 14};
    static const uint8_t digit_9[] = {14, 17, 17, 15, 1, 1, 14};

    switch (letter)
    {
    case 'C':
        return c;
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
    case 'W':
        return w;
    case 'x':
        return x;
    case '0':
        return digit_0;
    case '1':
        return digit_1;
    case '2':
        return digit_2;
    case '3':
        return digit_3;
    case '4':
        return digit_4;
    case '5':
        return digit_5;
    case '6':
        return digit_6;
    case '7':
        return digit_7;
    case '8':
        return digit_8;
    case '9':
        return digit_9;
    default:
        return NULL;
    }
}

static void draw_text_at(RenderContext *ctx, const char *text, int x, int y,
                         int scale, SDL_Color color)
{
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

static void draw_centered_text(RenderContext *ctx, const char *text, int y,
                               int scale, SDL_Color color, int width)
{
    int text_width = (int)strlen(text) * 6 * scale - scale;
    draw_text_at(ctx, text, (width - text_width) / 2, y, scale, color);
}

static void draw_hud(RenderContext *ctx, const State *st)
{
    SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 0, 255);
    SDL_Rect hud_background = {0, 0, SCREEN_WIDTH, HUD_HEIGHT};
    SDL_RenderFillRect(ctx->renderer, &hud_background);

    int center_x = 18;
    int center_y = HUD_HEIGHT / 2;
    int radius = 8;
    SDL_SetRenderDrawColor(ctx->renderer, 255, 255, 0, 255);
    for (int y = -radius; y <= radius; y++)
    {
        for (int x = -radius; x <= radius; x++)
        {
            if (x * x + y * y <= radius * radius)
                SDL_RenderDrawPoint(ctx->renderer, center_x + x, center_y + y);
        }
    }

    char lives_text[16];
    snprintf(lives_text, sizeof lives_text, "x %u", (unsigned)st->lives);
    draw_text_at(ctx, lives_text, 34, (HUD_HEIGHT - 14) / 2, 2,
                 (SDL_Color){255, 255, 255, 255});

    char score_text[24];
    snprintf(score_text, sizeof score_text, "SCORE %d", (int)st->score);
    draw_centered_text(ctx, score_text, (HUD_HEIGHT - 14) / 2, 2,
                       (SDL_Color){255, 255, 255, 255}, SCREEN_WIDTH);
}

void render_game_over(RenderContext *ctx)
{
    if (!ctx || !ctx->renderer)
        return;

    const char *title = "YOU LOST";
    const char *prompt = "PRESS ANYTHING TO RETRY";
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

void render_game_won(RenderContext *ctx, int score)
{
    if (!ctx || !ctx->renderer)
        return;

    const char *title = "YOU WON";
    const char *prompt = "PRESS ANYTHING TO RETRY";
    char score_text[24];
    snprintf(score_text, sizeof score_text, "SCORE %d", score);
    int width;
    int height;
    if (SDL_GetRendererOutputSize(ctx->renderer, &width, &height) != 0)
        return;

    int scale = width / ((int)strlen(prompt) * 6);
    if (scale > 6)
        scale = 6;
    if (scale < 1)
        scale = 1;
    int block_height = 25 * scale;
    int top = (height - block_height) / 2;

    SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 0, 255);
    SDL_RenderClear(ctx->renderer);
    draw_centered_text(ctx, title, top, scale, (SDL_Color){255, 255, 0, 255}, width);
    draw_centered_text(ctx, score_text, top + 8 * scale,
                       scale, (SDL_Color){255, 255, 255, 255}, width);
    draw_centered_text(ctx, prompt, top + 17 * scale,
                       scale, (SDL_Color){255, 255, 255, 255}, width);
    SDL_RenderPresent(ctx->renderer);
}
