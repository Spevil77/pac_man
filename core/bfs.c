#include "bfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int get_neighbor(const Maze *maze, uint16_t tile, int direction)
{
    uint8_t x;
    uint8_t y;
    tile_xy(maze, tile, &x, &y);

    switch (direction)
    {
    case 0:
        if (y > 0)
            return (int)tile - maze->width;
        break;
    case 1:
        if (x < maze->width - 1)
            return (int)tile + 1;
        break;
    case 2:
        if (y < maze->height - 1)
            return (int)tile + maze->width;
        break;
    case 3:
        if (x > 0)
            return (int)tile - 1;
        break;
    default:
        break;
    }

    return -1;
}

int bfs_build_distance_matrix(const Maze *maze, DistanceMatrix *out)
{
    if (!maze || !out || !maze->is_wall ||
        maze->width == 0 || maze->height == 0 ||
        maze->n_tiles == 0 || maze->n_tiles > MAX_MAZE_TILES)
    {
        if (out)
            bfs_free_distance_matrix(out);
        return 0;
    }

    bfs_free_distance_matrix(out);
    out->n_tiles = maze->n_tiles;

    out->dist = malloc((size_t)maze->n_tiles *
                       (size_t)maze->n_tiles * sizeof *out->dist);
    if (!out->dist)
    {
        perror("bfs_build_distance_matrix: out->dist malloc failed");
        out->n_tiles = 0;
        return 0;
    }

    size_t matrix_size = (size_t)maze->n_tiles * maze->n_tiles;
    out->tiles_by_distance = malloc(matrix_size * sizeof *out->tiles_by_distance);
    out->reachable_counts = calloc(maze->n_tiles, sizeof *out->reachable_counts);
    if (!out->tiles_by_distance || !out->reachable_counts)
    {
        perror("bfs_build_distance_matrix: ordered tile allocation failed");
        bfs_free_distance_matrix(out);
        return 0;
    }

    for (size_t i = 0; i < matrix_size; i++)
    {
        out->dist[i] = UINT16_MAX;
    }

    int *queue = malloc((size_t)maze->n_tiles * sizeof *queue);
    if (!queue)
    {
        perror("bfs_build_distance_matrix: queue malloc failed");
        bfs_free_distance_matrix(out);
        out->n_tiles = 0;
        return 0;
    }

    int *visited = malloc((size_t)maze->n_tiles * sizeof *visited);
    if (!visited)
    {
        perror("bfs_build_distance_matrix: visited malloc failed");
        free(queue);
        bfs_free_distance_matrix(out);
        out->n_tiles = 0;
        return 0;
    }

    for (uint16_t src = 0; src < maze->n_tiles; src++)
    {
        if (maze->is_wall[src])
        {
            continue;
        }

        size_t front = 0;
        size_t back = 0;
        memset(visited, 0, (size_t)maze->n_tiles * sizeof *visited);
        visited[src] = 1;
        queue[back++] = src;
        out->dist[(uint32_t)src * maze->n_tiles + src] = 0;

        while (front < back)
        {
            uint16_t current = (uint16_t)queue[front++];
            uint16_t distance =
                out->dist[(uint32_t)src * maze->n_tiles + current];

            for (int direction = 0; direction < 4; direction++)
            {
                int neighbor = get_neighbor(maze, current, direction);
                if (neighbor != -1 && !visited[neighbor] && !maze->is_wall[neighbor])
                {
                    visited[neighbor] = 1;
                    queue[back++] = (uint16_t)neighbor;
                    out->dist[(uint32_t)src * maze->n_tiles + neighbor] =
                        (uint16_t)(distance + 1);
                }
            }

            uint32_t offset = (uint32_t)src * maze->n_tiles;
            out->reachable_counts[src] = (uint16_t)back;
            for (size_t i = 0; i < back; i++)
                out->tiles_by_distance[offset + i] = (uint16_t)queue[i];
        }
    }

    free(visited);
    free(queue);
    return 1;
}

void bfs_free_distance_matrix(DistanceMatrix *dm)
{
    if (!dm)
        return;

    if (dm->dist)
    {
        free(dm->dist);
        dm->dist = NULL;
    }
    free(dm->tiles_by_distance);
    dm->tiles_by_distance = NULL;
    free(dm->reachable_counts);
    dm->reachable_counts = NULL;
    dm->n_tiles = 0;
}