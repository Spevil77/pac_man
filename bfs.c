
 #include "bfs.h"
#include <stdlib.h>

int bfs_build_distance_matrix(const Maze *maze, DistanceMatrix *out) {
    if (!maze || !out || !maze->is_wall ||
        maze->n_tiles == 0 || maze->n_tiles > MAX_MAZE_TILES) {
        return 0;
    }

    size_t n = maze->n_tiles;
    uint16_t *dist = malloc(n * n * sizeof *dist);
    if (!dist) return 0;

    for (size_t i = 0; i < n * n; i++) dist[i] = UINT16_MAX;

    static const int dx[] = {0, 1, 0, -1};
    static const int dy[] = {-1, 0, 1, 0};
    uint16_t queue[MAX_MAZE_TILES];


    for (size_t start = 0; start < n; start++) {
        if (maze->is_wall[start]) continue;

        uint16_t *row = &dist[start * n];
        size_t head = 0, tail = 0;
        row[start] = 0;
        queue[tail++] = (uint16_t)start;

        while (head < tail) {
            uint16_t tile = queue[head++];
            int x = tile % maze->width;
            int y = tile / maze->width;

            for (int i = 0; i < 4; i++) {
                int nx = x + dx[i], ny = y + dy[i];
                if (nx < 0 || nx >= maze->width || ny < 0 || ny >= maze->height) {
                    continue;
                }
                uint16_t next = (uint16_t)(ny * maze->width + nx);
                if (maze->is_wall[next] || row[next] != UINT16_MAX) continue;
                row[next] = (uint16_t)(row[tile] + 1);
                queue[tail++] = next;
            }
        }
    }

    out->dist = dist;
    out->n_tiles = maze->n_tiles;
    return 1;
}

void bfs_free_distance_matrix(DistanceMatrix *dm) {
    if (dm->dist) {
        free(dm->dist);
        dm->dist = NULL;
    }
}
