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
#include <SDL2/SDL.h>

/* Build with `make game`, then run from `game/`: `../build/game [human|minimax] [depth]`
 * Decouples logic ticks from render frames per Phase 0 -- the game runs one
 * logic step every LOGIC_TICK_MS and renders every frame in between. */
#define LOGIC_TICK_MS 200
#define PAC_TURN_BUFFER_MS (2 * LOGIC_TICK_MS)
#define GHOST_UNLOCK_INTERVAL_MS 3000u

static void reset_game(State *st, const Maze *maze)
{
    memset(st, 0, sizeof *st);
    st->pac_pos = maze->pac_spawn;
    st->n_ghosts = maze->n_ghost_spawns;
    memcpy(st->ghost_pos, maze->ghost_spawn,
           st->n_ghosts * sizeof st->ghost_pos[0]);
    for (uint16_t tile = 0; tile < maze->n_tiles; tile++)
    {
        st->pellets[tile] = maze->has_pellet[tile];
        st->pellets_remaining += maze->has_pellet[tile] != 0;
    }
}

int main(int argc, char *argv[])
{
    PacControlConfig cfg = {.mode = CONTROL_HUMAN, .minimax_depth = 3, .human_input = DIR_NONE};
    if (argc > 1 && strcmp(argv[1], "minimax") == 0)
        cfg.mode = CONTROL_MINIMAX;
    if (argc > 2)
        cfg.minimax_depth = atoi(argv[2]);

    Maze maze = {0};
    if (!maze_load_from_file(&maze, "../assets/maze.txt"))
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
    int print_tree_this_tick = 1;
    PacTurnBuffer pac_turn = {0};
    Uint32 last_tick = SDL_GetTicks();
    Uint32 game_started_at = last_tick;

    while (!quit)
    {
        Direction new_input;
        int key_pressed = 0;
        quit = poll_input(&new_input, &key_pressed);
        if (quit)
            break;

        if (game_over)
        {
            if (key_pressed)
            {
                reset_game(&st, &maze);
                memset(&pac_turn, 0, sizeof pac_turn);
                cfg.human_input = DIR_NONE;
                game_over = 0;
                last_tick = SDL_GetTicks();
                game_started_at = last_tick;
            }
        }
        else if (cfg.mode == CONTROL_HUMAN && new_input != DIR_NONE)
        {
            cfg.human_input = new_input;
            pac_turn_buffer_input(&pac_turn, &maze, &st, cfg.human_input, SDL_GetTicks());
        }

        if (!game_over && SDL_GetTicks() - last_tick >= LOGIC_TICK_MS)
        {
            last_tick = SDL_GetTicks();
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
                uint32_t current_tick =
                    (last_tick - game_started_at) / LOGIC_TICK_MS;
                Direction pac_dir = DIR_NONE;
                minimax_decide_with_ghost_unlocks(
                    st, &maze, &dm, &weights, cfg.minimax_depth,
                    current_tick, LOGIC_TICK_MS, GHOST_UNLOCK_INTERVAL_MS,
                    &pac_stats, &pac_dir);
                apply_move(&maze, &st, 0, pac_dir);
            }
            else
            {
                Direction pac_dir = get_pac_move(&st, &maze, &dm, &weights, &cfg);
                apply_move(&maze, &st, 0, pac_dir);
            }

            if (check_lose(&st, &before))
            {
                game_over = 1;
            }
            else if (check_win(&st, &maze))
            {
                quit = 1;
            }
            else
            {
                Uint32 elapsed = last_tick - game_started_at;
                for (int g = 1; g <= st.n_ghosts; g++)
                {
                    if (elapsed < (Uint32)g * GHOST_UNLOCK_INTERVAL_MS)
                        break;

                    if (print_tree_this_tick)
                        printf("Minimax search trees for first game tick (depth 1):\n");
                    Direction ghost_dir = DIR_NONE;
                    ghost_stats.print_tree = print_tree_this_tick;
                    minimax_decide_for_agent(st, &maze, &dm, &weights, g,
                                             print_tree_this_tick ? 1 : cfg.minimax_depth,
                                             &ghost_stats, &ghost_dir);
                    apply_move(&maze, &st, g, ghost_dir);
                    print_tree_this_tick = 0;
                }
                if (check_lose(&st, &before))
                    game_over = 1;
            }
        }

        if (quit)
            break;
        if (game_over)
            render_game_over(ctx);
        else
            render_frame(ctx, &maze, &st);
        SDL_Delay(16);
    }

    render_destroy(ctx);
    bfs_free_distance_matrix(&dm);
    maze_free(&maze);
    return 0;
}
