#include "../core/maze.h"
#include "../core/minimax.h"
#include <assert.h>

int main(void)
{
    Maze loaded = {0};
    assert(maze_load_from_file(&loaded, "assets/maze.txt"));
    assert(loaded.has_pellet[tile_index(&loaded, 6, 11)] == 1);
    assert(loaded.has_pellet[tile_index(&loaded, 7, 11)] == 0);
    assert(loaded.has_pellet[loaded.pac_spawn] == 0);
    assert(loaded.is_wall[0] == 1 && loaded.has_pellet[0] == 0);
    maze_free(&loaded);

    int walls[9] = {0};
    walls[1] = 1;

    Maze maze = {0};
    maze.width = 3;
    maze.height = 3;
    maze.is_wall = walls;
    maze.n_tiles = 9;

    State st = {0};
    st.pac_pos = 4;
    st.n_ghosts = 1;
    st.ghost_pos[0] = 4;

    Direction moves[4];
    int n_moves = legal_moves(&maze, &st, 0, moves);
    assert(n_moves == 3);
    assert(moves[0] == DIR_RIGHT);
    assert(moves[1] == DIR_DOWN);
    assert(moves[2] == DIR_LEFT);

    st.pac_dir = DIR_UP;
    n_moves = legal_moves(&maze, &st, 0, moves);
    assert(n_moves == 3);
    assert(moves[1] == DIR_DOWN);
    apply_move(&maze, &st, 0, DIR_DOWN);
    assert(st.pac_pos == 7 && st.pac_dir == DIR_DOWN);
    st.pac_pos = 4;
    st.pac_dir = DIR_UP;

    apply_move(&maze, &st, 0, DIR_UP);
    assert(st.pac_pos == 4);

    st.ghost_dir[0] = DIR_UP;
    n_moves = legal_moves(&maze, &st, 1, moves);
    assert(n_moves == 2);
    assert(moves[0] == DIR_RIGHT);
    assert(moves[1] == DIR_LEFT);
    apply_move(&maze, &st, 1, DIR_UP);
    assert(st.ghost_pos[0] == 4);
    apply_move(&maze, &st, 1, DIR_DOWN);
    assert(st.ghost_pos[0] == 4);

    walls[5] = 1;
    walls[3] = 1;
    n_moves = legal_moves(&maze, &st, 1, moves);
    assert(n_moves == 1 && moves[0] == DIR_DOWN);
    apply_move(&maze, &st, 1, DIR_DOWN);
    assert(st.ghost_pos[0] == 7);
    st.ghost_pos[0] = 4;
    walls[5] = 0;
    walls[3] = 0;

    State overlap = {0};
    overlap.n_ghosts = 2;
    overlap.ghost_pos[0] = 3;
    overlap.ghost_pos[1] = 5;
    apply_move(&maze, &overlap, 1, DIR_RIGHT);
    assert(overlap.ghost_pos[0] == 4);
    apply_move(&maze, &overlap, 2, DIR_LEFT);
    assert(overlap.ghost_pos[1] == 5);
    apply_move(&maze, &overlap, 1, DIR_DOWN);
    assert(overlap.ghost_pos[0] == 7);
    apply_move(&maze, &overlap, 2, DIR_LEFT);
    assert(overlap.ghost_pos[1] == 4);

    SearchStats stats = {0};
    EvalWeights weights = {0};
    DistanceMatrix distances = {0};
    assert(bfs_build_distance_matrix(&maze, &distances));
    Direction ghost_move = DIR_NONE;
    st.pac_pos = 0;
    minimax_decide_for_agent(st, &maze, &distances, &weights, 1, 1,
                             &stats, &ghost_move);
    assert(ghost_move == DIR_RIGHT);

    apply_move(&maze, &st, 0, DIR_RIGHT);
    apply_move(&maze, &st, 0, DIR_LEFT);
    apply_move(&maze, &st, 0, DIR_UP);
    assert(st.pac_pos == 0);

    st.pellets[3] = 1;
    apply_move(&maze, &st, 0, DIR_DOWN);
    assert(st.pac_pos == 3);
    assert(st.pellets[3] == 0);
    assert(st.score == 1);
    bfs_free_distance_matrix(&distances);
    return 0;
}
