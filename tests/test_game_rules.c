#include "../core/game_rules.h"
#include "../core/maze.h"
#include <assert.h>

int main(void)
{
    Maze maze = {0};
    assert(maze_load_from_file(&maze, "assets/maze.txt"));
    uint16_t power_tile = tile_index(&maze, 3, 1);
    uint16_t regular_tile = tile_index(&maze, 4, 1);
    assert(maze.has_power[power_tile]);
    assert(!maze.has_pellet[power_tile]);

    State st = {0};
    st.pac_pos = tile_index(&maze, 2, 1);
    st.n_ghosts = maze.n_ghost_spawns;
    for (int ghost = 0; ghost < st.n_ghosts; ghost++)
        st.ghost_pos[ghost] = maze.ghost_spawn[ghost];
    game_rules_reset(&st, &maze);
    assert(st.lives == START_LIVES);
    uint16_t initial_pellets = st.pellets_remaining;
    assert(initial_pellets > 2);
    assert(st.power_pellets[power_tile] == 1);
    assert(st.ghost_wait_ticks[0] == GHOST_UNLOCK_INTERVAL_TICKS);
    assert(st.ghost_wait_ticks[1] == 2 * GHOST_UNLOCK_INTERVAL_TICKS);
    update_ghost_wait(&st);
    assert(st.ghost_wait_ticks[0] == GHOST_UNLOCK_INTERVAL_TICKS - 1);
    assert(st.ghost_wait_ticks[1] == 2 * GHOST_UNLOCK_INTERVAL_TICKS - 1);

    apply_move(&maze, &st, 0, DIR_RIGHT);
    assert(st.pac_pos == power_tile);
    assert(st.pellets_remaining == initial_pellets - 1);
    assert(st.score == 1);
    assert(st.power_pellets[power_tile] == 0);
    assert(st.ghost_scared[0] == POWER_PELLET_SCARED_TICKS);
    assert(!check_win(&st, &maze));

    apply_move(&maze, &st, 0, DIR_RIGHT);
    assert(st.pac_pos == regular_tile);
    assert(st.pellets_remaining == initial_pellets - 2);
    assert(st.score == 2);
    assert(!check_win(&st, &maze));

    State before = st;
    before.pac_pos = power_tile;
    st.ghost_pos[0] = st.pac_pos;
    assert(!check_lose(&st, &before, &maze));
    assert(st.lives == START_LIVES);
    assert(st.score == 2 + GHOST_EAT_BONUS);
    assert(st.ghost_pos[0] == maze.ghost_spawn[0]);
    assert(st.ghost_scared[0] == 0);
    assert(st.ghost_wait_ticks[0] == GHOST_UNLOCK_INTERVAL_TICKS);

    st.pac_pos = power_tile;
    st.ghost_pos[0] = power_tile;
    st.ghost_scared[0] = 0;
    before = st;
    before.pac_pos = maze.pac_spawn;
    assert(!check_lose(&st, &before, &maze));
    assert(st.lives == START_LIVES - 1);
    assert(st.pac_pos == maze.pac_spawn);
    assert(st.ghost_pos[0] == maze.ghost_spawn[0]);
    assert(st.ghost_wait_ticks[0] == GHOST_UNLOCK_INTERVAL_TICKS);
    assert(st.ghost_wait_ticks[1] == 2 * GHOST_UNLOCK_INTERVAL_TICKS);

    st.pac_pos = power_tile;
    st.ghost_pos[0] = power_tile;
    st.lives = 1;
    before = st;
    before.pac_pos = maze.pac_spawn;
    assert(check_lose(&st, &before, &maze));
    assert(st.pac_dead);
    assert(st.lives == 0);

    st.ghost_scared[0] = 2;
    update_scared(&st);
    assert(st.ghost_scared[0] == 1);
    update_scared(&st);
    assert(st.ghost_scared[0] == 0);

    maze_free(&maze);
    return 0;
}
