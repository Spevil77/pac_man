#ifndef MAZE_H
#define MAZE_H

#include <stdint.h>
#include "state.h"

/* Maze layout and spawn positions, stored as row-major tile indices. */
typedef struct {
    uint8_t  width;
    uint8_t  height;
    int     *is_wall;        /* one value per tile: 1 = wall, 0 = walkable */
    int     *has_pellet;     /* one value per tile: 1 = pellet, 0 = no pellet */
    uint16_t n_tiles;
    uint16_t pac_spawn;
    uint16_t ghost_spawn[MAX_GHOSTS];
    uint8_t  n_ghost_spawns;
} Maze;

/* Load a rectangular text layout ('#' wall, '.' pellet, ' ' empty floor,
 * 'p' Pac spawn, 'g' ghost spawn).
 * The maze must be zero-initialized. Returns 1 on success, 0 on failure.
 * Allocates is_wall and has_pellet; call maze_free() to release them. */
int  maze_load_from_file(Maze *maze, const char *path);
void maze_free(Maze *maze);

/* Fills out_moves with up to 4 legal Direction values for `agent` at its
 * current position in `st` (agent 0 = Pac-Man, 1..n_ghosts = ghosts).
 * Pac-Man may reverse freely; ghosts may reverse only at dead ends.
 * Returns the count written. */
int legal_moves(const Maze *maze, const State *st, int agent, Direction out_moves[4]);

/* Applies `dir` if legal. Ghosts cannot move onto another ghost's tile;
 * lower-index ghosts are applied first and have priority. Also updates
 * pellets/score if Pac-Man enters a pellet tile. */
void apply_move(const Maze *maze, State *st, int agent, Direction dir);

/* Tile index <-> (x, y) helpers, used by bfs.c and eval.c */
uint16_t tile_index(const Maze *maze, uint8_t x, uint8_t y);
void     tile_xy(const Maze *maze, uint16_t tile, uint8_t *x, uint8_t *y);

#endif /* MAZE_H */
