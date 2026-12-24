#include "eval.h"
#include "bfs.h"

EvalWeights eval_default_weights(void)
{
    EvalWeights w;
    w.w_ghost_proximity = 0.2f;
    w.w_pac_food_distance = -2.0f;
    w.w_pac_reachable_count = -3.0f;
    w.w_scared_ticks = 1.5f;
    w.w_pellets_remaining = -2.0f;
    w.w_flanking = 0.0f; /* TODO: tune once the base terms work */
    return w;
}

float evaluate(const State *st, const Maze *maze, const DistanceMatrix *dm,
               const EvalWeights *weights)
{
    if (st->pac_dead)
    {
        return -100000.0f;
    }

    float score = 0.0f;
    uint16_t nearest_ghost_dist = UINT16_MAX;
    int nearby_ghosts = 0;
    int scared_ticks = 0;
    for (int i = 0; i < st->n_ghosts; i++)
    {
        if (st->ghost_pos[i] == st->pac_pos)
            return -100000.0f;

        uint16_t distance = bfs_distance(dm, st->pac_pos, st->ghost_pos[i]);
        if (distance < nearest_ghost_dist)
            nearest_ghost_dist = distance;
        if (distance <= 3 && st->ghost_scared[i] == 0)
            nearby_ghosts++;
        scared_ticks += st->ghost_scared[i];
    }
    if (nearest_ghost_dist != UINT16_MAX)
        score += weights->w_ghost_proximity * nearest_ghost_dist;
    score += weights->w_pac_reachable_count * (float)nearby_ghosts;
    score += weights->w_scared_ticks * (float)scared_ticks;

    uint16_t nearest_pellet_dist = UINT16_MAX;
    int pellets_remaining = 0;
    for (uint16_t tile = 0; tile < maze->n_tiles; tile++)
    {
        if (!st->pellets[tile])
            continue;

        pellets_remaining++;
        uint16_t distance = bfs_distance(dm, st->pac_pos, tile);
        if (distance < nearest_pellet_dist)
            nearest_pellet_dist = distance;
    }

    score += weights->w_pellets_remaining * (float)pellets_remaining;
    if (nearest_pellet_dist != UINT16_MAX)
        score += weights->w_pac_food_distance * nearest_pellet_dist;

    return score;
}
