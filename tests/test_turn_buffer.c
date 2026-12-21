#include "../core/pac_control.h"
#include <assert.h>

static void test_buffered_turn(void)
{
    int walls[15];
    for (int tile = 0; tile < 15; tile++) walls[tile] = 1;
    walls[3] = 0;
    walls[6] = 0;
    walls[7] = 0;
    walls[8] = 0;

    Maze maze = {0};
    maze.width = 5;
    maze.height = 3;
    maze.is_wall = walls;
    maze.n_tiles = 15;

    State st = {0};
    st.pac_pos = 6;
    st.pac_dir = DIR_RIGHT;

    PacTurnBuffer buffer = {.direction = DIR_RIGHT};
    pac_turn_buffer_input(&buffer, &maze, &st, DIR_UP, 1000);
    assert(buffer.buffered_direction == DIR_UP);

    assert(pac_turn_buffer_update(&buffer, &maze, &st, 1000, 400) == DIR_RIGHT);
    apply_move(&maze, &st, 0, DIR_RIGHT);
    assert(st.pac_pos == 7);
    pac_turn_buffer_update(&buffer, &maze, &st, 1000, 400);

    assert(pac_turn_buffer_update(&buffer, &maze, &st, 1200, 400) == DIR_RIGHT);
    apply_move(&maze, &st, 0, DIR_RIGHT);
    assert(st.pac_pos == 8);
    pac_turn_buffer_update(&buffer, &maze, &st, 1200, 400);
    assert(buffer.direction == DIR_UP);
    assert(buffer.buffered_direction == DIR_NONE);

    assert(pac_turn_buffer_update(&buffer, &maze, &st, 1400, 400) == DIR_UP);
    apply_move(&maze, &st, 0, DIR_UP);
    assert(st.pac_pos == 3);
}

static void test_expiration_and_replacement(void)
{
    int walls[15];
    for (int tile = 0; tile < 15; tile++) walls[tile] = 1;
    walls[6] = 0;
    walls[7] = 0;
    walls[8] = 0;

    Maze maze = {0};
    maze.width = 5;
    maze.height = 3;
    maze.is_wall = walls;
    maze.n_tiles = 15;

    State st = {0};
    st.pac_pos = 6;
    st.pac_dir = DIR_RIGHT;

    PacTurnBuffer buffer = {.direction = DIR_RIGHT};
    pac_turn_buffer_input(&buffer, &maze, &st, DIR_UP, 2000);
    assert(pac_turn_buffer_update(&buffer, &maze, &st, 2000, 400) == DIR_RIGHT);
    apply_move(&maze, &st, 0, DIR_RIGHT);
    pac_turn_buffer_update(&buffer, &maze, &st, 2000, 400);
    apply_move(&maze, &st, 0, DIR_RIGHT);
    pac_turn_buffer_update(&buffer, &maze, &st, 2200, 400);
    assert(st.pac_pos == 8);

    assert(pac_turn_buffer_update(&buffer, &maze, &st, 2400, 400) == DIR_RIGHT);
    assert(buffer.buffered_direction == DIR_NONE);
    apply_move(&maze, &st, 0, DIR_RIGHT);
    assert(st.pac_pos == 8);

    st.pac_pos = 7;
    buffer.direction = DIR_RIGHT;
    pac_turn_buffer_input(&buffer, &maze, &st, DIR_UP, 3000);
    pac_turn_buffer_input(&buffer, &maze, &st, DIR_DOWN, 3100);
    assert(buffer.buffered_direction == DIR_DOWN);
    assert(buffer.buffered_at_ms == 3100);

    pac_turn_buffer_input(&buffer, &maze, &st, DIR_LEFT, 3200);
    assert(buffer.direction == DIR_LEFT);
    assert(buffer.buffered_direction == DIR_NONE);
    apply_move(&maze, &st, 0, DIR_LEFT);
    assert(st.pac_pos == 6);
}

int main(void)
{
    test_buffered_turn();
    test_expiration_and_replacement();
    return 0;
}
