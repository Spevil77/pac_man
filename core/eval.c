#include "eval.h"
#include "bfs.h"

EvalWeights eval_default_weights(void)
{
    EvalWeights w;
    w.w_ghost_proximity = 0.4f;
    w.w_pac_food_distance = -0.1f;
    w.w_pac_reachable_count = -2.2f;
    w.w_scared_ticks = 2.0f;
    w.w_pellets_remaining = -5.0f;
    w.w_flanking = 0.4f;
    return w;
}

float evaluate(const State *st, const Maze *maze, const DistanceMatrix *dm,
               const EvalWeights *weights)
{
    (void)maze;
    if (st->pac_dead)
    {
        return -100000.0f;
    }

    float score = 0.0f;
    uint16_t nearest_ghost_dist = UINT16_MAX;
    int nearby_ghosts = 0;
    int scared_ticks = 0;
    float ghost_distance_sum = 0.0f;
    float ghost_distance_squared_sum = 0.0f;
    int reachable_ghosts = 0;
    for (int i = 0; i < st->n_ghosts; i++)
    {
        scared_ticks += st->ghost_scared[i];
        if (st->ghost_scared[i] > 0)
            continue;
        if (st->ghost_pos[i] == st->pac_pos)
            return -100000.0f;

        uint16_t distance = bfs_distance(dm, st->pac_pos, st->ghost_pos[i]);
        if (distance != UINT16_MAX)
        {
            float ghost_distance = (float)distance;
            ghost_distance_sum += ghost_distance;
            ghost_distance_squared_sum += ghost_distance * ghost_distance;
            reachable_ghosts++;
        }
        if (distance < nearest_ghost_dist)
            nearest_ghost_dist = distance;
        if (distance <= 3)
            nearby_ghosts++;
    }
    if (nearest_ghost_dist != UINT16_MAX)
        score += weights->w_ghost_proximity * nearest_ghost_dist;
    if (reachable_ghosts > 1)
    {
        float mean_distance = ghost_distance_sum / reachable_ghosts;
        float distance_variance =
            ghost_distance_squared_sum / reachable_ghosts -
            mean_distance * mean_distance;
        score -= weights->w_flanking * distance_variance;
    }
    score += weights->w_pac_reachable_count * (float)nearby_ghosts;
    score += weights->w_scared_ticks * (float)scared_ticks;

    uint16_t nearest_pellet_dist =
        bfs_nearest_marked_distance(dm, st->pac_pos, st->pellets);
    score += weights->w_pellets_remaining * (float)st->pellets_remaining;
    if (nearest_pellet_dist != UINT16_MAX)
        score += weights->w_pac_food_distance * nearest_pellet_dist;

    return score;
}
