#include "game_rules.h"

static void respawn_ghost(State *st, const Maze *maze, int i) {
    if (maze->n_ghost_spawns > 0) {
        st->ghost_pos[i] = maze->ghost_spawn[i % maze->n_ghost_spawns];
    }
    st->ghost_dir[i] = DIR_NONE;
    st->ghost_scared[i] = 0;
}

void game_rules_reset(State *st, const Maze *maze) {
    for (int tile = 0; tile < maze->n_tiles; tile++) {
        st->power_pellets[tile] = (uint8_t)maze->has_power[tile];
    }
    st->lives = START_LIVES;
}

int check_lose(State *st, const State *before, const Maze *maze) {
    int caught = 0;

    for (int i = 0; i < st->n_ghosts; i++) {
        int same_tile = st->ghost_pos[i] == st->pac_pos;
        int crossed = st->ghost_pos[i] == before->pac_pos &&
                      before->ghost_pos[i] == st->pac_pos;
        if (!same_tile && !crossed) continue;

        if (st->ghost_scared[i] > 0) {
            respawn_ghost(st, maze, i);
            st->score += GHOST_BONUS;
        } else {
            caught = 1;
        }
    }

    if (!caught) return 0;

    if (st->lives > 0) st->lives--;
    if (st->lives == 0) {
        st->pac_dead = 1;
        return 1;
    }

    /* il reste des vies : tout le monde retourne a son point de depart */
    st->pac_pos = maze->pac_spawn;
    st->pac_dir = DIR_NONE;
    for (int i = 0; i < st->n_ghosts; i++) respawn_ghost(st, maze, i);
    return 0;
}

void update_scared(State *st) {
    for (int i = 0; i < st->n_ghosts; i++) {
        if (st->ghost_scared[i] > 0) st->ghost_scared[i]--;
    }
}

int check_win(const State *st, const Maze *maze) {
    for (int tile = 0; tile < maze->n_tiles; tile++) {
        if (st->pellets[tile] || st->power_pellets[tile]) return 0;
    }
    return 1;
}
