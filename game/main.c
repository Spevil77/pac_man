#include "../core/state.h"
#include "../core/maze.h"
#include "../core/bfs.h"
#include "../core/eval.h"
#include "../core/pac_control.h"
#include "../core/minimax.h"
#include "../render/render.h"
#include "../render/input.h"
#include "../core/game_rules.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <SDL2/SDL.h>

/* Compiler avec `make game`, puis lancer depuis `game/` :
 * `../build/game [human|minimax] [depth]`.
 * Les ticks logiques sont indépendants des images rendues : le jeu exécute
 * une étape toutes les LOGIC_TICK_MS et dessine une image entre chaque étape. */
#define LOGIC_TICK_MS 200
#define PAC_TURN_BUFFER_MS (2 * LOGIC_TICK_MS)
static void reset_game(State *st, const Maze *maze)
{
    memset(st, 0, sizeof *st);
    st->pac_pos = maze->pac_spawn;
    st->n_ghosts = maze->n_ghost_spawns;
    memcpy(st->ghost_pos, maze->ghost_spawn,
           st->n_ghosts * sizeof st->ghost_pos[0]);
    game_rules_reset(st, maze);
}

static int load_maze(Maze *maze)
{
    char exe_dir[MAX_PATH];
    char exe_asset_path[MAX_PATH + 32];

    if (maze_load_from_file(maze, "assets/maze.txt"))
        return 1;
    if (maze_load_from_file(maze, "../assets/maze.txt"))
        return 1;

    DWORD length = GetModuleFileNameA(NULL, exe_dir, MAX_PATH);
    if (length > 0 && length < MAX_PATH)
    {
        char *separator = strrchr(exe_dir, '\\');
        if (separator)
        {
            *separator = '\0';
            snprintf(exe_asset_path, sizeof exe_asset_path,
                     "%s\\assets\\maze.txt", exe_dir);
            if (maze_load_from_file(maze, exe_asset_path))
                return 1;
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    PacControlConfig cfg = {.mode = CONTROL_HUMAN, .minimax_depth = 3, .human_input = DIR_NONE};
    if (argc > 1 && strcmp(argv[1], "minimax") == 0)
        cfg.mode = CONTROL_MINIMAX;
    if (argc > 2)
        cfg.minimax_depth = atoi(argv[2]);

    Maze maze = {0};
    if (!load_maze(&maze))
        return 1;

    DistanceMatrix dm = {0};
    bfs_build_distance_matrix(&maze, &dm);

    EvalWeights weights = eval_default_weights();

    State st = {0};
    reset_game(&st, &maze);

    RenderContext *ctx = render_init(&maze, 32);
    if (!ctx)
    {
        bfs_free_distance_matrix(&dm);
        maze_free(&maze);
        return 1;
    }

    SearchStats ghost_stats = {0};
    ghost_stats.use_alpha_beta = 1;

    int quit = 0;
    int game_over = 0;
    int game_won = 0;
    PacTurnBuffer pac_turn = {0};
    Uint32 last_tick = SDL_GetTicks();

    while (!quit)
    {
        Direction new_input;
        int key_pressed = 0;
        quit = poll_input(&new_input, &key_pressed);
        if (quit)
            break;

        if (game_over || game_won)
        {
            if (key_pressed)
            {
                reset_game(&st, &maze);
                memset(&pac_turn, 0, sizeof pac_turn);
                cfg.human_input = DIR_NONE;
                game_over = 0;
                game_won = 0;
                last_tick = SDL_GetTicks();
            }
        }
        else if (cfg.mode == CONTROL_HUMAN && new_input != DIR_NONE)
        {
            cfg.human_input = new_input;
            pac_turn_buffer_input(&pac_turn, &maze, &st, cfg.human_input, SDL_GetTicks());
        }

        if (!game_over && !game_won &&
            SDL_GetTicks() - last_tick >= LOGIC_TICK_MS)
        {
            last_tick = SDL_GetTicks();
            update_ghost_wait(&st);
            State before = st;

            if (cfg.mode == CONTROL_HUMAN)
            {
                Direction pac_dir = pac_turn_buffer_update(
                    &pac_turn, &maze, &st, last_tick, PAC_TURN_BUFFER_MS);
                apply_move(&maze, &st, 0, pac_dir);
                pac_turn_buffer_update(&pac_turn, &maze, &st, last_tick,
                                       PAC_TURN_BUFFER_MS);
            }
            else if (cfg.mode == CONTROL_MINIMAX)
            {
                SearchStats pac_stats = {0};
                pac_stats.use_alpha_beta = 1;
                Direction pac_dir = DIR_NONE;
                minimax_decide(st, &maze, &dm, &weights, cfg.minimax_depth,
                               &pac_stats, &pac_dir);
                apply_move(&maze, &st, 0, pac_dir);
            }
            else
            {
                Direction pac_dir = get_pac_move(&st, &maze, &dm, &weights, &cfg);
                apply_move(&maze, &st, 0, pac_dir);
            }

            if (check_lose(&st, &before, &maze))
            {
                game_over = 1;
            }
            else if (check_win(&st, &maze))
            {
                game_won = 1;
            }
            else
            {
                for (int g = 1; g <= st.n_ghosts; g++)
                {
                    if (st.ghost_wait_ticks[g - 1] > 0)
                        continue;

                    Direction ghost_dir = DIR_NONE;
                    minimax_decide_for_agent(st, &maze, &dm, &weights, g,
                                             cfg.minimax_depth, &ghost_stats,
                                             &ghost_dir);
                    apply_move_with_distances(&maze, &st, g, ghost_dir, &dm);
                }
                if (check_lose(&st, &before, &maze))
                    game_over = 1;
                if (!game_over)
                    update_scared(&st);
            }
        }

        if (quit)
            break;
        if (game_over)
            render_game_over(ctx);
        else if (game_won)
            render_game_won(ctx, st.score);
        else
            render_frame(ctx, &maze, &st);
        SDL_Delay(16);
    }

    render_destroy(ctx);
    bfs_free_distance_matrix(&dm);
    maze_free(&maze);
    return 0;
}
