#ifndef GAME_RULES_H
#define GAME_RULES_H
#include "state.h"
#include "maze.h"

int check_lose(State *st, const State *before);
int check_win(const State *st, const Maze *maze);
#endif
