#ifndef EVAL_H
#define EVAL_H

#include "state.h"
#include "maze.h"
#include "bfs.h"

/* Weights live here, not scattered through minimax.c, so Phase 4 step 6
 * (tune weights by simulation) only ever touches this one file/struct. */
typedef struct {
    float w_ghost_proximity;      /* default -1.0, ghost perspective: closer is better */
    float w_pac_food_distance;    /* default +0.6 */
    float w_pac_reachable_count;  /* default -2.0 */
    float w_scared_ticks;         /* default +1.5 */
    float w_pellets_remaining;    /* default +0.8 */
    float w_flanking;             /* bonus for ghosts spread around pac, see note below */
} EvalWeights;

EvalWeights eval_default_weights(void);

/* Ghost-perspective evaluation (minimising): terminal case first
 * (pac_dead -> -100000 ghost / +100000 pac), else the weighted sum from
 * Phase 3. Uses `dm` for all distance lookups -- never raw BFS during this
 * call, the matrix must already be built. */
float evaluate(const State *st, const Maze *maze, const DistanceMatrix *dm,
                const EvalWeights *weights);

#endif /* EVAL_H */
