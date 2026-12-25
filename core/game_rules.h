#ifndef GAME_RULES_H
#define GAME_RULES_H
#include "state.h"
#include "maze.h"

enum {
    START_LIVES = 3,
    POWER_PELLET_SCARED_TICKS = 20,
    GHOST_EAT_BONUS = 10,
    GHOST_UNLOCK_INTERVAL_TICKS = 15
};

void game_rules_reset(State *st, const Maze *maze);
int check_lose(State *st, const State *before, const Maze *maze);
int check_win(const State *st, const Maze *maze);
void update_scared(State *st);
void update_ghost_wait(State *st);
#endif
