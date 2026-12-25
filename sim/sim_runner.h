#ifndef SIM_RUNNER_H
#define SIM_RUNNER_H

#include "../core/bfs.h"
#include "../core/eval.h"
#include "../core/maze.h"

#define SIM_MAX_THREADS 64

typedef enum
{
    SIM_PAC_GREEDY,
    SIM_PAC_MINIMAX
} SimPacMode;

typedef enum
{
    SIM_GHOST_GREEDY,
    SIM_GHOST_MINIMAX
} SimGhostMode;

typedef struct
{
    int n_games;
    int pac_depth;
    int ghost_depth;
    unsigned seed;
    double epsilon;
    int threads;
    SimPacMode pac_mode;
    SimGhostMode ghost_mode;
    int randomize_ghost_ties;
} SimConfig;

typedef struct
{
    int games_played;
    int pac_wins;
    int pac_deaths;
    int timeouts;
    int randomized_moves;
    int randomized_ghost_moves;
    int threads_used;
    long total_score;
} SimResult;

int sim_run_batch(const Maze *maze, const DistanceMatrix *dm,
                  const EvalWeights *weights, const SimConfig *config,
                  SimResult *result);

#endif
