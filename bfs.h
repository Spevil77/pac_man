#ifndef BFS_H
#define BFS_H

#include <stdint.h>
#include "maze.h"

/* Precomputed all-pairs tile distance matrix: dist[a][b] = BFS distance in
 * moves from tile a to tile b, or UINT16_MAX if unreachable. Built once at
 * level load (one BFS per tile) so the evaluation function can do O(1)
 * lookups instead of re-running BFS during search. */
typedef struct {
    uint16_t *dist;     /* flat n_tiles * n_tiles array */
    uint16_t  n_tiles;
} DistanceMatrix;

int  bfs_build_distance_matrix(const Maze *maze, DistanceMatrix *out);
void bfs_free_distance_matrix(DistanceMatrix *dm);

static inline uint16_t bfs_distance(const DistanceMatrix *dm, uint16_t a, uint16_t b) {
    return dm->dist[(uint32_t)a * dm->n_tiles + b];
}

#endif /* BFS_H */
