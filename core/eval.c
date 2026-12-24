#include "eval.h"
#include <stdio.h>
#include "bfs.h"

EvalWeights eval_default_weights(void)
{
    EvalWeights w;
    w.w_ghost_proximity = -1.0f;
    w.w_pac_food_distance = 0.6f;
    w.w_pac_reachable_count = -2.0f;
    w.w_scared_ticks = 1.5f;
    w.w_pellets_remaining = 0.8f;
    w.w_flanking = 0.0f; /* TODO: tune once the base terms work */
    return w;
}

void tri(uint16_t tab[], int taille)
{
    for (int i = 0; i < taille; i++)
    {
        int min = i;
        for (int j = i + 1; j < taille; j++)
        {
            if (tab[j] < tab[min])
            {
                min = j;
            }
        };
        int aux = tab[i];
        tab[i] = tab[min];
        tab[min] = aux;
    };
}

float evaluate(const State *st, const Maze *maze, const DistanceMatrix *dm,
               const EvalWeights *weights)
{
    (void)maze;
    if (st->pac_dead)
    {
        return -100000.0f; /* ghost perspective: pac dead is great for ghosts */
    }

    float score = 0.0f;
    uint16_t pac_pos = st->pac_pos;
    uint16_t ghost_pos[MAX_GHOSTS];
    uint16_t ghost_dist[MAX_GHOSTS];
    for (int i = 0; i < st->n_ghosts; i++)
    {
        ghost_pos[i] = st->ghost_pos[i];
        ghost_dist[i] = bfs_distance(dm, pac_pos, ghost_pos[i]);
    }
    tri(ghost_dist, st->n_ghosts);
    uint16_t nearest_ghost_dist = ghost_dist[0];
    score += weights->w_ghost_proximity * nearest_ghost_dist;

    /* TODO:
     * 1. nearest_ghost_dist = min over ghosts of bfs_distance(dm, pac_pos, ghost_pos[i])
     *    score += weights->w_ghost_proximity * nearest_ghost_dist
     * 2. nearest_pellet_dist = min BFS distance from pac to any tile where
     *    pellets[tile] is nonzero
     *    score += weights->w_pac_food_distance * nearest_pellet_dist
     * 3. ghost_count_pac_can_reach_soon -- count ghosts within some horizon
     *    score += weights->w_pac_reachable_count * that_count
     * 4. score += weights->w_scared_ticks * sum(ghost_scared[i])
     * 5. score += weights->w_pellets_remaining * count of nonzero pellet entries
     * 6. flanking bonus -- start with variance of ghost->pac BFS distances
     *    (low variance ~ spread out), see conversation notes before trying
     *    the position-based version
     */
    (void)weights;
    (void)st;

    return score;
}
