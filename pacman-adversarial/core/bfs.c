#include "bfs.h"
#include <stdlib.h>
#include <string.h>

int bfs_build_distance_matrix(const Maze *maze, DistanceMatrix *out) {
    (void)maze; (void)out;
    /* TODO: allocate dist[n_tiles * n_tiles], run one BFS per walkable tile,
     * and use is_wall to find its walkable neighbors. */
    return 0;
}

void bfs_free_distance_matrix(DistanceMatrix *dm) {
    if (dm->dist) {
        free(dm->dist);
        dm->dist = NULL;
    }
}
