#ifndef BFS_H
#define BFS_H

#include <stdint.h>
#include "maze.h"

/* Distances pré-calculées entre toutes les cases et ordre BFS pour chaque
 * source. Dans tiles_by_distance, les cases sont triées de la plus proche à
 * la plus éloignée, ce qui permet de s'arrêter à la première correspondance.
 * La matrice est construite une seule fois au chargement du niveau. */
struct DistanceMatrix {
    uint16_t *dist;               /* Tableau plat de n_tiles * n_tiles éléments. */
    uint16_t *tiles_by_distance;  /* Tableau plat de n_tiles * n_tiles éléments. */
    uint16_t *reachable_counts;   /* Nombre de cases accessibles depuis chaque source. */
    uint16_t  n_tiles;
};

int  bfs_build_distance_matrix(const Maze *maze, DistanceMatrix *out);
void bfs_free_distance_matrix(DistanceMatrix *dm);

static inline uint16_t bfs_distance(const DistanceMatrix *dm, uint16_t a, uint16_t b) {
    return dm->dist[(uint32_t)a * dm->n_tiles + b];
}

static inline uint16_t bfs_nearest_marked_distance(const DistanceMatrix *dm,
                                                   uint16_t src,
                                                   const int *marked) {
    uint32_t offset = (uint32_t)src * dm->n_tiles;
    for (uint16_t i = 0; i < dm->reachable_counts[src]; i++) {
        uint16_t tile = dm->tiles_by_distance[offset + i];
        if (marked[tile])
            return dm->dist[offset + tile];
    }
    return UINT16_MAX;
}

#endif /* Fin de garde BFS_H. */
