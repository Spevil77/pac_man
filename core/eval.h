#ifndef EVAL_H
#define EVAL_H

#include "state.h"
#include "maze.h"
#include "bfs.h"

/* Weights live here,
 * (tune weights by simulation) only ever touches this one file/struct. */
typedef struct
{
    float w_ghost_proximity;     /* default +0.2 */
    float w_pac_food_distance;   /* default -2.0 */
    float w_pac_reachable_count; /* default -3.0 */
    float w_scared_ticks;        /* default +1.5 */
    float w_pellets_remaining;   /* default -2.0 */
    float w_flanking;            /* bonus for ghosts spread around pac, see note below */
} EvalWeights;

EvalWeights eval_default_weights(void);

/* Pac-Man-perspective evaluation: higher scores favor Pac-Man and lower
 * scores favor the ghosts. Uses `dm` for all distance lookups; the matrix
 * must already be built. */
float evaluate(const State *st, const Maze *maze, const DistanceMatrix *dm,
               const EvalWeights *weights);

#endif /* EVAL_H */
