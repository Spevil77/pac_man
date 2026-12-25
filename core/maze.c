#include "maze.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int maze_load_from_file(Maze *maze, const char *path)
{
    enum
    {
        LINE_BUFFER_SIZE = 258
    };
    char cells[MAX_MAZE_TILES];
    char line[LINE_BUFFER_SIZE];
    size_t width = 0;
    size_t height = 0;
    size_t n_tiles = 0;
    size_t line_number = 0;
    uint16_t pac_spawn = 0;
    uint16_t ghost_spawn[MAX_GHOSTS] = {0};
    uint8_t n_ghost_spawns = 0;
    int pac_spawn_found = 0;

    if (!maze || !path)
    {
        fprintf(stderr, "maze_load_from_file: maze and path must not be null\n");
        return 0;
    }

    FILE *file = fopen(path, "r");
    if (!file)
    {
        perror(path);
        return 0;
    }

    int failed = 0;
    while (fgets(line, sizeof line, file))
    {
        line_number++;
        size_t line_length = strlen(line);

        if (line_length > 0 && line[line_length - 1] == '\n')
        {
            line_length--;
        }
        else if (!feof(file))
        {
            fprintf(stderr, "%s:%zu: maze row is too long\n", path, line_number);
            failed = 1;
            break;
        }

        if (line_length > 0 && line[line_length - 1] == '\r')
        {
            line_length--;
        }
        if (line_length == 0)
        {
            fprintf(stderr, "%s:%zu: maze rows must not be empty\n", path, line_number);
            failed = 1;
            break;
        }
        if (line_length > UINT8_MAX)
        {
            fprintf(stderr, "%s:%zu: maze width exceeds %u tiles\n",
                    path, line_number, (unsigned)UINT8_MAX);
            failed = 1;
            break;
        }
        if (width == 0)
        {
            width = line_length;
        }
        else if (line_length != width)
        {
            fprintf(stderr, "%s:%zu: expected row width %zu, got %zu\n",
                    path, line_number, width, line_length);
            failed = 1;
            break;
        }
        if (height >= UINT8_MAX || n_tiles + line_length > sizeof cells)
        {
            fprintf(stderr, "%s:%zu: maze exceeds the supported %zu tiles\n",
                    path, line_number, sizeof cells);
            failed = 1;
            break;
        }

        for (size_t x = 0; x < line_length; x++)
        {
            char cell = line[x];
            if (cell != '#' && cell != '.' && cell != ' ' &&
                cell != 'p' && cell != 'g')
            {
                fprintf(stderr, "%s:%zu: invalid maze character 0x%02X\n",
                        path, line_number, (unsigned char)cell);
                failed = 1;
                break;
            }
            if (cell == 'p')
            {
                if (pac_spawn_found)
                {
                    fprintf(stderr, "%s:%zu: maze has more than one Pac-Man spawn\n",
                            path, line_number);
                    failed = 1;
                    break;
                }
                pac_spawn = (uint16_t)n_tiles;
                pac_spawn_found = 1;
            }
            else if (cell == 'g')
            {
                if (n_ghost_spawns >= MAX_GHOSTS)
                {
                    fprintf(stderr, "%s:%zu: maze has more than %d ghost spawns\n",
                            path, line_number, MAX_GHOSTS);
                    failed = 1;
                    break;
                }
                ghost_spawn[n_ghost_spawns++] = (uint16_t)n_tiles;
            }
            cells[n_tiles++] = cell;
        }
        if (failed)
        {
            break;
        }
        height++;
    }

    if (!failed && ferror(file))
    {
        fprintf(stderr, "maze_load_from_file: error reading '%s'\n", path);
        failed = 1;
    }
    if (!failed && height == 0)
    {
        fprintf(stderr, "%s: maze file is empty\n", path);
        failed = 1;
    }
    if (!failed && !pac_spawn_found)
    {
        fprintf(stderr, "%s: maze is missing a Pac-Man spawn ('p')\n", path);
        failed = 1;
    }
    if (fclose(file) != 0 && !failed)
    {
        perror(path);
        failed = 1;
    }
    if (failed)
    {
        return 0;
    }

    int *is_wall = malloc(n_tiles * sizeof *is_wall);
    if (!is_wall)
    {
        perror("maze_load_from_file: malloc");
        return 0;
    }
    int *has_pellet = malloc(n_tiles * sizeof *has_pellet);
    if (!has_pellet)
    {
        free(is_wall);
        perror("maze_load_from_file: malloc");
        return 0;
    }

    for (size_t tile = 0; tile < n_tiles; tile++)
    {
        is_wall[tile] = cells[tile] == '#';
        has_pellet[tile] = cells[tile] == '.';
    }

    maze_free(maze);
    maze->width = (uint8_t)width;
    maze->height = (uint8_t)height;
    maze->n_tiles = (uint16_t)n_tiles;
    maze->pac_spawn = pac_spawn;
    memcpy(maze->ghost_spawn, ghost_spawn, sizeof ghost_spawn);
    maze->n_ghost_spawns = n_ghost_spawns;
    maze->is_wall = is_wall;
    maze->has_pellet = has_pellet;
    return 1;
}

void maze_free(Maze *maze)
{
    if (maze->is_wall)
    {
        free(maze->is_wall);
        maze->is_wall = NULL;
    }
    if (maze->has_pellet)
    {
        free(maze->has_pellet);
        maze->has_pellet = NULL;
    }
    maze->width = 0;
    maze->height = 0;
    maze->n_tiles = 0;
    maze->pac_spawn = 0;
    memset(maze->ghost_spawn, 0, sizeof maze->ghost_spawn);
    maze->n_ghost_spawns = 0;
}

uint16_t tile_index(const Maze *maze, uint8_t x, uint8_t y)
{
    return (uint16_t)((uint16_t)y * maze->width + x);
}

void tile_xy(const Maze *maze, uint16_t tile, uint8_t *x, uint8_t *y)
{
    *x = (uint8_t)(tile % maze->width);
    *y = (uint8_t)(tile / maze->width);
}

int legal_moves(const Maze *maze, const State *st, int agent, Direction out_moves[4])
{
    static const Direction directions[] = {DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT};
    static const int dx[] = {0, 1, 0, -1};
    static const int dy[] = {-1, 0, 1, 0};

    if (!maze || !st || !out_moves || !maze->is_wall ||
        maze->width == 0 || maze->height == 0 ||
        st->n_ghosts > MAX_GHOSTS || agent < 0 ||
        agent > st->n_ghosts || agent > MAX_GHOSTS)
    {
        return 0;
    }

    uint16_t tile = agent == 0 ? st->pac_pos : st->ghost_pos[agent - 1];
    if (tile >= maze->n_tiles || tile >= MAX_MAZE_TILES || maze->is_wall[tile])
    {
        return 0;
    }

    Direction reverse = DIR_NONE;
    if (agent != 0)
    {
        switch ((Direction)st->ghost_dir[agent - 1])
        {
        case DIR_UP:
            reverse = DIR_DOWN;
            break;
        case DIR_DOWN:
            reverse = DIR_UP;
            break;
        case DIR_LEFT:
            reverse = DIR_RIGHT;
            break;
        case DIR_RIGHT:
            reverse = DIR_LEFT;
            break;
        case DIR_NONE:
            break;
        }
    }

    int x = tile % maze->width;
    int y = tile / maze->width;
    Direction candidates[4];
    int n_candidates = 0;
    for (int i = 0; i < 4; i++)
    {
        int next_x = x + dx[i];
        int next_y = y + dy[i];
        if (next_x < 0 || next_x >= maze->width ||
            next_y < 0 || next_y >= maze->height)
        {
            continue;
        }

        uint16_t next_tile = tile_index(maze, (uint8_t)next_x, (uint8_t)next_y);
        if (!maze->is_wall[next_tile])
        {
            candidates[n_candidates++] = directions[i];
        }
    }

    int n_moves = 0;
    for (int i = 0; i < n_candidates; i++)
    {
        if (agent == 0 || candidates[i] != reverse)
        {
            out_moves[n_moves++] = candidates[i];
        }
    }

    if (n_moves == 0 && n_candidates > 0)
    {
        out_moves[n_moves++] = candidates[0];
    }
    return n_moves;
}

void apply_move(const Maze *maze, State *st, int agent, Direction dir)
{
    Direction legal[4];
    int n_legal = legal_moves(maze, st, agent, legal);
    int is_legal = 0;
    for (int i = 0; i < n_legal; i++)
    {
        if (legal[i] == dir)
        {
            is_legal = 1;
            break;
        }
    }
    if (!is_legal)
    {
        return;
    }

    uint16_t *position;
    uint8_t *last_dir;
    if (agent == 0)
    {
        position = &st->pac_pos;
        last_dir = &st->pac_dir;
    }
    else
    {
        position = &st->ghost_pos[agent - 1];
        last_dir = &st->ghost_dir[agent - 1];
    }

    uint16_t destination = *position;
    switch (dir)
    {
    case DIR_UP:
        destination = (uint16_t)(destination - maze->width);
        break;
    case DIR_DOWN:
        destination = (uint16_t)(destination + maze->width);
        break;
    case DIR_LEFT:
        destination--;
        break;
    case DIR_RIGHT:
        destination++;
        break;
    default:
        return;
    }

    if (agent != 0)
    {
        for (int i = 0; i < st->n_ghosts; i++)
        {
            if (i != agent - 1 && st->ghost_pos[i] == destination)
                return;
        }
    }

    *position = destination;
    *last_dir = (uint8_t)dir;

    if (agent == 0 && *position < maze->n_tiles && *position < MAX_MAZE_TILES)
    {
        if (st->pellets[*position])
        {
            st->pellets[*position] = 0;
            if (st->pellets_remaining > 0)
                st->pellets_remaining--;
            st->score += 1;
        }
    }
}
