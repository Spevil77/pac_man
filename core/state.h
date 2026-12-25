#ifndef STATE_H
#define STATE_H

#include <stdint.h>

#define MAX_GHOSTS 4
#define MAX_MAZE_TILES 1024

typedef enum {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

/* Agent index convention used throughout minimax.c and eval.c:
 *   agent == 0        -> Pac-Man (max node)
 *   agent 1..N_GHOSTS  -> ghosts, in fixed order (min nodes)
 * A ply completes when the ghost index wraps back to 0. */
typedef struct {
    uint16_t pac_pos;                /* tile index into the maze's flat tile array */
    uint8_t  pac_dir;                /* last direction moved, for no-reversing rule */
    uint8_t  pac_dead;

    uint16_t ghost_pos[MAX_GHOSTS];
    uint8_t  ghost_dir[MAX_GHOSTS];
    uint8_t  ghost_scared[MAX_GHOSTS];   /* ticks remaining scared, 0 = not scared */

    int      pellets[MAX_MAZE_TILES]; /* 1 = pellet present, 0 = empty */
    uint16_t pellets_remaining;       /* kept in sync as Pac-Man collects pellets */
    int16_t  score;

    uint8_t  n_ghosts;                /* how many of ghost_pos[] are active (<= MAX_GHOSTS) */
} State;

/* State is passed/copied by value during search. Its pellet array has one
 * entry per supported maze tile, so copies include the full pellet layout. */

#endif /* STATE_H */
