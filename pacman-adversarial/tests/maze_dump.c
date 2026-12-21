#include "../core/maze.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    Maze maze = {0};
    if (!maze_load_from_file(&maze, "../assets/maze.txt"))
    {
        return EXIT_FAILURE;
    }

    for (uint16_t y = 0; y < maze.height; y++)
    {
        for (uint16_t x = 0; x < maze.width; x++)
        {
            uint16_t tile = tile_index(&maze, x, y);
            putchar(maze.is_wall[tile] ? '#' : '.');
        }
        putchar('\n');
    }

    maze_free(&maze);
    return EXIT_SUCCESS;
}
