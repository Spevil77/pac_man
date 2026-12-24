#include "game_rules.h"
int check_lose(State *st, const State *before) {
    for (int i = 0; i < st->n_ghosts; i++) {
        /* meme case a la fin du tick */
        int same_tile = st->ghost_pos[i] == st->pac_pos;
        /*pacman et le fntome ont echange leurs cases (ils se sont croises)*/
        int crossed = st->ghost_pos[i] == before->pac_pos &&
                      before->ghost_pos[i] == st->pac_pos;
        if (same_tile || crossed) {
            st->pac_dead = 1;
            return 1;
        }
    }
    return 0;
}

int check_win(const State *st, const Maze *maze) {
    for (int tile = 0; tile < maze->n_tiles; tile++) {
        if (st->pellets[tile]) return 0;
    }
    return 1;
}
