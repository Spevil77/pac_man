#include "../core/bfs.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int walls[15] = {0};

    walls[2] = 1;
    walls[7] = 1;
    walls[12] = 1;

    Maze maze = {0};
    maze.width = 5;
    maze.height = 3;
    maze.n_tiles = 15;
    maze.is_wall = walls;

    DistanceMatrix dm = {0};
    assert(bfs_build_distance_matrix(&maze, &dm));

    struct
    {
        uint16_t from;
        uint16_t to;
        uint16_t expected;
    } checks[] = {
        {0, 0, 0},
        {0, 1, 1},
        {0, 4, UINT16_MAX},
        {0, 10, 2},
        {3, 4, 1},
        {3, 14, 3},
        {0, 14, UINT16_MAX},
        {0, 2, UINT16_MAX},
    };

    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++)
    {
        uint16_t actual = bfs_distance(&dm, checks[i].from, checks[i].to);
        printf("tile %u -> tile %u: shortest path = ",
               (unsigned)checks[i].from, (unsigned)checks[i].to);
        if (actual == UINT16_MAX)
        {
            printf("unreachable\n");
        }
        else
        {
            printf("%u\n", (unsigned)actual);
        }
        assert(actual == checks[i].expected);
    }

    int pellets[15] = {0};
    pellets[1] = 1;
    pellets[10] = 1;
    assert(bfs_nearest_marked_distance(&dm, 0, pellets) == 1);
    pellets[1] = 0;
    pellets[10] = 0;
    pellets[4] = 1;
    assert(bfs_nearest_marked_distance(&dm, 0, pellets) == UINT16_MAX);

    bfs_free_distance_matrix(&dm);
    printf("BFS test passed\n");
    return 0;
}
