#include "../core/bfs.h"
#include "../core/eval.h"
#include "../core/maze.h"
#include "sim_runner.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Pac-Man minimax contre des fantômes gloutons.
 * Depuis sim/ : ../build/sim_minimax <n_games> <pac_depth> <seed>
 * [randomize_ties] [threads]. */
int main(int argc, char *argv[])
{
    srand((unsigned)time(NULL));
    int n_games = argc > 1 ? atoi(argv[1]) : 1000;
    int pac_depth = argc > 2 ? atoi(argv[2]) : 3;
    unsigned seed = argc > 3 ? (unsigned)atoi(argv[3])
                             : (unsigned)(1 + rand() % 999);
    int randomize_ties = argc > 4 ? atoi(argv[4]) : 1;
    int threads = argc > 5 ? atoi(argv[5]) : 0;

    if (argc > 6 || n_games <= 0 || pac_depth <= 0 ||
        threads < 0 || threads > SIM_MAX_THREADS ||
        (randomize_ties != 0 && randomize_ties != 1))
    {
        fprintf(stderr,
                "Usage: %s [n_games] [pac_depth] [seed] "
                "[randomize_ties 0|1] [threads]\n",
                argv[0]);
        return 1;
    }

    Maze maze = {0};
    if (!maze_load_from_file(&maze, "../assets/maze.txt"))
        return 1;

    DistanceMatrix dm = {0};
    if (!bfs_build_distance_matrix(&maze, &dm))
    {
        maze_free(&maze);
        return 1;
    }

    EvalWeights weights = eval_default_weights();
    SimConfig config = {
        .n_games = n_games,
        .pac_depth = pac_depth,
        .ghost_depth = 0,
        .seed = seed,
        .epsilon = 0.0,
        .threads = threads,
        .pac_mode = SIM_PAC_MINIMAX,
        .ghost_mode = SIM_GHOST_GREEDY,
        .randomize_ghost_ties = randomize_ties,
    };
    SimResult result;
    if (!sim_run_batch(&maze, &dm, &weights, &config, &result))
    {
        bfs_free_distance_matrix(&dm);
        maze_free(&maze);
        return 1;
    }

    printf("games=%d pac=minimax pac_depth=%d ghosts=greedy seed=%u "
           "win_rate=%.3f avg_score=%.1f randomized_ghost_moves=%d "
           "threads=%d deaths=%d timeouts=%d\n",
           result.games_played, pac_depth, seed,
           (double)result.pac_wins / result.games_played,
           (double)result.total_score / result.games_played,
           result.randomized_ghost_moves, result.threads_used,
           result.pac_deaths, result.timeouts);

    bfs_free_distance_matrix(&dm);
    maze_free(&maze);
    return 0;
}
