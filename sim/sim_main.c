#include "../core/bfs.h"
#include "../core/eval.h"
#include "../core/maze.h"
#include "sim_runner.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Pac-Man glouton contre des fantômes minimax.
 * Depuis sim/ : ../build/sim <n_games> <ghost_depth> <seed> [epsilon] [threads]. */
int main(int argc, char *argv[])
{
    srand((unsigned)time(NULL));
    int n_games = argc > 1 ? atoi(argv[1]) : 1000;
    int ghost_depth = argc > 2 ? atoi(argv[2]) : 3;
    unsigned seed = argc > 3 ? (unsigned)atoi(argv[3])
                             : (unsigned)(1 + rand() % 999);
    double epsilon = (double)rand() / ((double)RAND_MAX + 1.0);
    int threads = argc > 5 ? atoi(argv[5]) : 0;
    if (argc > 4)
    {
        char *end = NULL;
        errno = 0;
        epsilon = strtod(argv[4], &end);
        if (errno == ERANGE || end == argv[4] || *end != '\0' ||
            !(epsilon >= 0.0 && epsilon <= 1.0))
        {
            fprintf(stderr, "epsilon must be a number from 0 to 1\n");
            return 1;
        }
    }
    if (argc > 6 || n_games <= 0 || ghost_depth <= 0 ||
        threads < 0 || threads > SIM_MAX_THREADS)
    {
        fprintf(stderr,
                "Usage: %s [n_games] [ghost_depth] [seed] "
                "[epsilon 0..1] [threads]\n",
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
        .pac_depth = 0,
        .ghost_depth = ghost_depth,
        .seed = seed,
        .epsilon = epsilon,
        .threads = threads,
        .pac_mode = SIM_PAC_GREEDY,
        .ghost_mode = SIM_GHOST_MINIMAX,
        .randomize_ghost_ties = 0,
    };
    SimResult result;
    if (!sim_run_batch(&maze, &dm, &weights, &config, &result))
    {
        bfs_free_distance_matrix(&dm);
        maze_free(&maze);
        return 1;
    }

    printf("games=%d depth=%d seed=%u win_rate=%.3f avg_score=%.1f "
           "epsilon=%.2f randomized_moves=%d threads=%d deaths=%d "
           "timeouts=%d\n",
           result.games_played, ghost_depth, seed,
           (double)result.pac_wins / result.games_played,
           (double)result.total_score / result.games_played,
           epsilon, result.randomized_moves, result.threads_used,
           result.pac_deaths, result.timeouts);

    bfs_free_distance_matrix(&dm);
    maze_free(&maze);
    return 0;
}
