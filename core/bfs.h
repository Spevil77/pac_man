#ifndef BFS_H
#define BFS_H

#include <stdint.h>
#include "maze.h"

/* Precomputed all-pairs tile distances and per-source BFS order. Tiles in
 * tiles_by_distance are ordered from nearest to farthest and let callers stop
 * at the first matching tile. Built once at level load. */
typedef struct {
    uint16_t *dist;               /* flat n_tiles * n_tiles array */
    uint16_t *tiles_by_distance;  /* flat n_tiles * n_tiles array */
    uint16_t *reachable_counts;   /* number of ordered tiles for each source */
    uint16_t  n_tiles;
} DistanceMatrix;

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

#endif /* BFS_H */
