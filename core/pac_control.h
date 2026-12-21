#ifndef PAC_CONTROL_H
#define PAC_CONTROL_H

#include "state.h"
#include "maze.h"
#include "bfs.h"
#include "eval.h"

typedef enum {
    CONTROL_HUMAN,     /* direction supplied externally (from render/input.c) */
    CONTROL_GREEDY,     /* BFS-toward-nearest-pellet, used for fast bulk simulation */
    CONTROL_MINIMAX     /* full depth-limited search, max node, for the AI demo build */
} PacControl;

typedef struct {
    PacControl mode;
    int        minimax_depth;   /* only used when mode == CONTROL_MINIMAX */
    Direction  human_input;     /* raw input used by get_pac_move in human mode */
} PacControlConfig;

typedef struct {
    Direction direction;
    Direction buffered_direction;
    uint32_t  buffered_at_ms;
} PacTurnBuffer;

/* Applies new input immediately when legal; otherwise buffers it until it
 * becomes legal or buffer_ms has elapsed. */
void pac_turn_buffer_input(PacTurnBuffer *buffer, const Maze *maze,
                           const State *st, Direction input, uint32_t now_ms);
Direction pac_turn_buffer_update(PacTurnBuffer *buffer, const Maze *maze,
                                 const State *st, uint32_t now_ms,
                                 uint32_t buffer_ms);

/* Returns one move for the selected control mode. The game loop uses the
 * turn-buffer helpers above for human SDL input; the simulation uses AI modes. */
Direction get_pac_move(const State *st, const Maze *maze, const DistanceMatrix *dm,
                        const EvalWeights *weights, const PacControlConfig *cfg);

#endif /* PAC_CONTROL_H */
