
#include "pac_control.h"
#include "minimax.h"

static int direction_is_legal(const Maze *maze, const State *st, Direction direction) {
    Direction legal_moves_list[4];
    int n_legal = legal_moves(maze, st, 0, legal_moves_list);
    for (int i = 0; i < n_legal; i++) {
        if (legal_moves_list[i] == direction) return 1;
    }
    return 0;
}

void pac_turn_buffer_input(PacTurnBuffer *buffer, const Maze *maze,
                           const State *st, Direction input, uint32_t now_ms) {
    if (!buffer || input == DIR_NONE) return;

    if (direction_is_legal(maze, st, input)) {
        buffer->direction = input;
        buffer->buffered_direction = DIR_NONE;
        return;
    }

    buffer->buffered_direction = input;
    buffer->buffered_at_ms = now_ms;
}

Direction pac_turn_buffer_update(PacTurnBuffer *buffer, const Maze *maze,
                                 const State *st, uint32_t now_ms,
                                 uint32_t buffer_ms) {
    if (!buffer || buffer->buffered_direction == DIR_NONE) {
        return buffer ? buffer->direction : DIR_NONE;
    }

    if ((uint32_t)(now_ms - buffer->buffered_at_ms) >= buffer_ms) {
        buffer->buffered_direction = DIR_NONE;
    } else if (direction_is_legal(maze, st, buffer->buffered_direction)) {
        buffer->direction = buffer->buffered_direction;
        buffer->buffered_direction = DIR_NONE;
    }

    return buffer->direction;
}


static Direction greedy_move(const State *st, const Maze *maze, const DistanceMatrix *dm) {
    Direction moves[4];
    int n = legal_moves(maze, st, 0, moves);
    if (n == 0 || !dm || !dm->dist) return DIR_NONE;

    Direction best_move = DIR_NONE;
    uint32_t best_dist = UINT32_MAX;

    for (int i = 0; i < n; i++) {
        State succ = *st;
        apply_move(maze, &succ, 0, moves[i]);

        uint32_t nearest = UINT16_MAX;
        for (uint16_t tile = 0; tile < maze->n_tiles; tile++) {
            if (!st->pellets[tile]) continue;
            uint16_t d = bfs_distance(dm, succ.pac_pos, tile);
            if (d < nearest) nearest = d;
        }

        if (nearest < best_dist || (nearest == best_dist && moves[i] < best_move)) {
            best_dist = nearest;
            best_move = moves[i];
        }
    }
    return best_move;
}

Direction get_pac_move(const State *st, const Maze *maze, const DistanceMatrix *dm,
                        const EvalWeights *weights, const PacControlConfig *cfg) {
    switch (cfg->mode) {
        case CONTROL_HUMAN:
            return cfg->human_input;

        case CONTROL_GREEDY:
            return greedy_move(st, maze, dm);

        case CONTROL_MINIMAX: {
            SearchStats stats = {0};
            stats.use_alpha_beta = 1;
            Direction best;
            minimax_decide(*st, maze, dm, weights, cfg->minimax_depth, &stats, &best);
            return best;
        }
    }
    return DIR_NONE;
}
