#include "../core/state.h"
#include "../core/maze.h"
#include "../core/bfs.h"
#include "../core/eval.h"
#include "../core/pac_control.h"
#include "../core/minimax.h"
#include <stdio.h>
#include <stdlib.h>

/* No SDL anywhere in this file -- this is what makes 1000-game batches fast.
 * Build with `make sim`, then run from `sim/`: `../build/sim <n_games> <ghost_depth> <seed>`
 *
 * Per the conversation notes: Pac-Man uses CONTROL_GREEDY here, not
 * CONTROL_MINIMAX, so only the ghosts' search cost scales with depth.
 * Reserve a CONTROL_MINIMAX Pac-Man for a one-off report demo, not this loop. */

typedef struct {
    int games_played;
    int pac_wins;
    long total_score;
} SimResult;

static SimResult run_batch(const Maze *maze, const DistanceMatrix *dm,
                            const EvalWeights *weights, int n_games,
                            int ghost_depth, unsigned seed) {
    SimResult result = {0};
    srand(seed);

    PacControlConfig pac_cfg = { .mode = CONTROL_GREEDY, .minimax_depth = 0, .human_input = DIR_NONE };
    SearchStats ghost_stats = {0};
    ghost_stats.use_alpha_beta = 1;

    for (int g = 0; g < n_games; g++) {
        State st = {0}; /* TODO: reset to maze's initial layout each game */

        int tick = 0;
        while (!st.pac_dead && tick < 10000 /* TODO: replace with "pellets remain" check */) {
            Direction pac_dir = get_pac_move(&st, maze, dm, weights, &pac_cfg);
            apply_move(maze, &st, 0, pac_dir);

            for (int gh = 1; gh <= st.n_ghosts; gh++) {
                Direction ghost_dir = DIR_NONE;
                minimax_decide_for_agent(st, maze, dm, weights, gh, ghost_depth,
                                         &ghost_stats, &ghost_dir);
                apply_move(maze, &st, gh, ghost_dir);
            }
            tick++;
        }

        result.games_played++;
        result.total_score += st.score;
        if (!st.pac_dead) result.pac_wins++;
    }
    return result;
}

int main(int argc, char *argv[]) {
    int n_games    = argc > 1 ? atoi(argv[1]) : 1000;
    int ghost_depth = argc > 2 ? atoi(argv[2]) : 2;
    unsigned seed  = argc > 3 ? (unsigned)atoi(argv[3]) : 42;

    Maze maze = {0};
    if (!maze_load_from_file(&maze, "../assets/maze.txt")) return 1;

    DistanceMatrix dm = {0};
    bfs_build_distance_matrix(&maze, &dm);

    EvalWeights weights = eval_default_weights();

    SimResult result = run_batch(&maze, &dm, &weights, n_games, ghost_depth, seed);

    printf("games=%d depth=%d seed=%u win_rate=%.3f avg_score=%.1f\n",
           result.games_played, ghost_depth, seed,
           (double)result.pac_wins / result.games_played,
           (double)result.total_score / result.games_played);

    bfs_free_distance_matrix(&dm);
    maze_free(&maze);
    return 0;
}
