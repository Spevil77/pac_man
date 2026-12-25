#ifndef MINIMAX_H
#define MINIMAX_H

#include "state.h"
#include "maze.h"
#include "bfs.h"
#include "eval.h"

typedef struct {
    uint32_t nodes_expanded;   /* reset before each top-level call; Phase 4 step 4 */
    int      use_alpha_beta;   /* 0 = plain minimax, 1 = alpha-beta + move ordering */
    int      print_tree;       /* print the current search as an ASCII tree */
} SearchStats;

/* Returns the evaluation of the best move for `agent` at the root, and
 * writes that move into *out_move (ignored if NULL). Deterministic
 * tie-breaking: lowest Direction enum value wins, per Phase 5.
 *
 * agent == 0             -> max node (Pac-Man)
 * agent in 1..n_ghosts    -> min node, one ghost per layer (NOT one joint
 *                            min layer -- each ghost commits in turn)
 * after last ghost moves  -> depth--, agent wraps to 0
 * depth == 0 || pac_dead  -> evaluate(st, ...)
 */
float minimax_decide(State st, const Maze *maze, const DistanceMatrix *dm,
                      const EvalWeights *weights, int depth,
                      SearchStats *stats, Direction *out_move);

/* Minimax Pac-Man search that mirrors the game's per-turn ghost unlocks.
 * current_tick is the number of completed logic intervals at the root. */
float minimax_decide_with_ghost_unlocks(
    State st, const Maze *maze, const DistanceMatrix *dm,
    const EvalWeights *weights, int depth, uint32_t current_tick,
    uint32_t logic_tick_ms, uint32_t ghost_unlock_interval_ms,
    SearchStats *stats, Direction *out_move);

/* Same as minimax_decide(), but starts the search at the requested agent. */
float minimax_decide_for_agent(State st, const Maze *maze, const DistanceMatrix *dm,
                               const EvalWeights *weights, int agent, int depth,
                               SearchStats *stats, Direction *out_move);

/* Internal recursive worker, exposed for the regression tests in tests/
 * so a test can call a fixed depth/agent directly without going through
 * the root wrapper. */
float minimax(State st, const Maze *maze, const DistanceMatrix *dm,
              const EvalWeights *weights, int agent, int depth,
              float alpha, float beta, SearchStats *stats, Direction *out_move);

#endif /* MINIMAX_H */
