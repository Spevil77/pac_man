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
    overlap.ghost_dir[0] = DIR_RIGHT;
    apply_move(&maze, &overlap, 1, DIR_RIGHT);
    assert(overlap.ghost_pos[0] == 4);
    apply_move(&maze, &overlap, 2, DIR_LEFT);
    assert(overlap.ghost_pos[1] == 5);
    assert(overlap.ghost_dir[1] == DIR_RIGHT);
    n_moves = legal_moves(&maze, &overlap, 2, moves);
    for (int i = 0; i < n_moves; i++)
        assert(moves[i] != DIR_LEFT);
    apply_move(&maze, &overlap, 1, DIR_DOWN);
    assert(overlap.ghost_pos[0] == 7);
    apply_move(&maze, &overlap, 2, DIR_LEFT);
    assert(overlap.ghost_pos[1] == 5);

    int corridor_walls[5] = {0};
    Maze corridor = {
        .width = 5,
        .height = 1,
        .is_wall = corridor_walls,
        .n_tiles = 5};
    State head_on = {0};
    head_on.n_ghosts = 2;
    head_on.ghost_pos[0] = 1;
    head_on.ghost_pos[1] = 3;
    apply_move(&corridor, &head_on, 1, DIR_RIGHT);
    apply_move(&corridor, &head_on, 2, DIR_LEFT);
    assert(head_on.ghost_pos[0] == 2);
    assert(head_on.ghost_pos[1] == 3);
    assert(head_on.ghost_dir[1] == DIR_RIGHT);
    n_moves = legal_moves(&corridor, &head_on, 2, moves);
    assert(n_moves == 1 && moves[0] == DIR_RIGHT);
    apply_move(&corridor, &head_on, 2, DIR_RIGHT);
    assert(head_on.ghost_pos[1] == 4);

    DistanceMatrix corridor_distances = {0};
    assert(bfs_build_distance_matrix(&corridor, &corridor_distances));
    State pursuing = {0};
    pursuing.pac_pos = 1;
    pursuing.n_ghosts = 1;
    pursuing.ghost_pos[0] = 3;
    pursuing.ghost_dir[0] = DIR_RIGHT;
    pursuing.pellets[4] = 1;
    pursuing.pellets_remaining = 1;
    n_moves = legal_moves_with_distances(
        &corridor, &pursuing, 1, &corridor_distances, moves);
    assert(n_moves == 2);
    assert(moves[1] == DIR_LEFT);
    State moving_away = pursuing;
    moving_away.pac_pos = 4;
    n_moves = legal_moves_with_distances(
        &corridor, &moving_away, 1, &corridor_distances, moves);
    assert(n_moves == 1 && moves[0] == DIR_RIGHT);
    EvalWeights pursuit_weights = eval_default_weights();
    SearchStats pursuit_stats = {0};
    Direction pursuit_move = DIR_NONE;
    minimax_decide_for_agent(pursuing, &corridor, &corridor_distances,
                             &pursuit_weights, 1, 1, &pursuit_stats,
                             &pursuit_move);
    assert(pursuit_move == DIR_LEFT);
    apply_move_with_distances(&corridor, &pursuing, 1, pursuit_move,
                              &corridor_distances);
    assert(pursuing.ghost_pos[0] == 2);
    bfs_free_distance_matrix(&corridor_distances);

    SearchStats stats = {0};
    EvalWeights weights = {0};
    DistanceMatrix distances = {0};
    assert(bfs_build_distance_matrix(&maze, &distances));
    Direction ghost_move = DIR_NONE;
    st.pac_pos = 0;
    st.pellets[8] = 1;
    st.pellets_remaining = 1;
    minimax_decide_for_agent(st, &maze, &distances, &weights, 1, 1,
                             &stats, &ghost_move);
    assert(ghost_move == DIR_LEFT);
    st.pellets[8] = 0;
    st.pellets_remaining = 0;

    int role_walls[25] = {0};
    Maze role_maze = {
        .width = 5,
        .height = 5,
        .is_wall = role_walls,
        .n_tiles = 25
    };
    DistanceMatrix role_distances = {0};
    assert(bfs_build_distance_matrix(&role_maze, &role_distances));
    State team = {0};
    team.pac_pos = 12;
    team.n_ghosts = 2;
    team.ghost_pos[0] = 6;
    team.ghost_pos[1] = 8;
    team.pellets[0] = 1;
    team.pellets_remaining = 1;
    SearchStats team_stats = {0};
    Direction chaser_move = DIR_NONE;
    minimax_decide_for_agent(team, &role_maze, &role_distances, &weights, 1, 1,
                             &team_stats, &chaser_move);
    apply_move(&role_maze, &team, 1, chaser_move);
    assert(bfs_distance(&role_distances, team.ghost_pos[0], team.pac_pos) <
           bfs_distance(&role_distances, 6, team.pac_pos));

    Direction flanker_move = DIR_NONE;
    minimax_decide_for_agent(team, &role_maze, &role_distances, &weights, 2, 1,
                             &team_stats, &flanker_move);
    assert(flanker_move == DIR_DOWN);
    bfs_free_distance_matrix(&role_distances);

    apply_move(&maze, &st, 0, DIR_RIGHT);
    apply_move(&maze, &st, 0, DIR_LEFT);
    apply_move(&maze, &st, 0, DIR_UP);
    assert(st.pac_pos == 0);

    st.pellets[3] = 1;
    st.pellets_remaining = 1;
    apply_move(&maze, &st, 0, DIR_DOWN);
    assert(st.pac_pos == 3);
    assert(st.pellets[3] == 0);
    assert(st.pellets_remaining == 0);
    assert(st.score == 1);
    bfs_free_distance_matrix(&distances);
    return 0;
}
