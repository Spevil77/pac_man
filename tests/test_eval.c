#include "../core/eval.h"
#include "../core/game_rules.h"
#include "../core/minimax.h"
#include "../core/pac_control.h"
#include <stdio.h>

static int pellets_remaining(const State *st, const Maze *maze)
{
    int count = 0;
    for (uint16_t tile = 0; tile < maze->n_tiles; tile++)
    {
        count += st->pellets[tile] != 0;
        count += st->power_pellets[tile] != 0;
    }
    return count;
}

int main(void)
{
    int walls[25] = {0};
    int maze_pellets[25] = {0};
    Maze maze = {
        .width = 5,
        .height = 5,
        .is_wall = walls,
        .has_pellet = maze_pellets,
        .n_tiles = 25,
    };
    DistanceMatrix dm = {0};
    if (!bfs_build_distance_matrix(&maze, &dm))
        return 1;

    EvalWeights weights = eval_default_weights();
    State before = {0};
    before.pac_pos = 12;
    before.pellets[13] = 1;
    before.pellets_remaining = 1;

    State after = before;
    apply_move(&maze, &after, 0, DIR_RIGHT);
    if (evaluate(&after, &maze, &dm, &weights) <=
        evaluate(&before, &maze, &dm, &weights))
    {
        puts("FAIL: collecting a pellet should improve Pac-Man's evaluation");
        bfs_free_distance_matrix(&dm);
        return 1;
    }

    SearchStats stats = {0};
    stats.use_alpha_beta = 1;
    Direction move = DIR_NONE;
    minimax_decide(before, &maze, &dm, &weights, 1, &stats, &move);
    if (move != DIR_RIGHT)
    {
        printf("FAIL: minimax chose direction %d instead of the pellet\n", move);
        bfs_free_distance_matrix(&dm);
        return 1;
    }

    State threatened = {0};
    threatened.pac_pos = 12;
    threatened.n_ghosts = 1;
    threatened.ghost_pos[0] = 13;
    threatened.pellets[0] = 1;
    threatened.pellets_remaining = 1;
    minimax_decide(threatened, &maze, &dm, &weights, 1, &stats, &move);
    if (move == DIR_RIGHT)
    {
        puts("FAIL: minimax moved Pac-Man onto a ghost");
        bfs_free_distance_matrix(&dm);
        return 1;
    }

    State safe_pellet = {0};
    safe_pellet.pac_pos = 12;
    safe_pellet.n_ghosts = 1;
    safe_pellet.ghost_pos[0] = 14;
    safe_pellet.pellets[11] = 1;
    safe_pellet.pellets_remaining = 1;
    minimax_decide(safe_pellet, &maze, &dm, &weights, 1, &stats, &move);
    if (move != DIR_LEFT)
    {
        printf("FAIL: minimax failed to take a safe pellet, chose direction %d\n", move);
        bfs_free_distance_matrix(&dm);
        return 1;
    }

    State near_ghost = {0};
    near_ghost.pac_pos = 12;
    near_ghost.n_ghosts = 1;
    near_ghost.ghost_pos[0] = 14;
    near_ghost.pellets[0] = 1;
    near_ghost.pellets_remaining = 1;
    State far_from_ghost = near_ghost;
    far_from_ghost.pac_pos = 0;

    weights.w_pac_food_distance = 0.0f;
    weights.w_pac_reachable_count = 0.0f;
    weights.w_pellets_remaining = 0.0f;
    if (evaluate(&far_from_ghost, &maze, &dm, &weights) <=
        evaluate(&near_ghost, &maze, &dm, &weights))
    {
        puts("FAIL: moving farther from a ghost should improve the evaluation");
        bfs_free_distance_matrix(&dm);
        return 1;
    }

    State collision = near_ghost;
    collision.ghost_pos[0] = collision.pac_pos;
    if (evaluate(&collision, &maze, &dm, &weights) != -100000.0f)
    {
        puts("FAIL: a shared Pac-Man/ghost tile should be terminal");
        bfs_free_distance_matrix(&dm);
        return 1;
    }
    collision.ghost_scared[0] = 1;
    if (evaluate(&collision, &maze, &dm, &weights) == -100000.0f)
    {
        puts("FAIL: a scared ghost should not make a shared tile terminal");
        bfs_free_distance_matrix(&dm);
        return 1;
    }

    State equal_ghost_distances = {0};
    equal_ghost_distances.pac_pos = 12;
    equal_ghost_distances.n_ghosts = 2;
    equal_ghost_distances.ghost_pos[0] = 10;
    equal_ghost_distances.ghost_pos[1] = 14;
    State unequal_ghost_distances = equal_ghost_distances;
    unequal_ghost_distances.ghost_pos[0] = 13;
    unequal_ghost_distances.ghost_pos[1] = 9;
    EvalWeights flanking_weights = {0};
    flanking_weights.w_flanking = weights.w_flanking;
    if (flanking_weights.w_flanking <= 0.0f ||
        evaluate(&equal_ghost_distances, &maze, &dm, &flanking_weights) <=
            evaluate(&unequal_ghost_distances, &maze, &dm, &flanking_weights))
    {
        puts("FAIL: lower ghost-distance variance should improve evaluation");
        bfs_free_distance_matrix(&dm);
        return 1;
    }

    bfs_free_distance_matrix(&dm);

    Maze game_maze = {0};
    if (!maze_load_from_file(&game_maze, "assets/maze.txt"))
        return 1;
    DistanceMatrix game_dm = {0};
    if (!bfs_build_distance_matrix(&game_maze, &game_dm))
    {
        maze_free(&game_maze);
        return 1;
    }

    State game = {0};
    game.pac_pos = game_maze.pac_spawn;
    game.n_ghosts = game_maze.n_ghost_spawns;
    for (uint8_t ghost = 0; ghost < game.n_ghosts; ghost++)
        game.ghost_pos[ghost] = game_maze.ghost_spawn[ghost];
    game_rules_reset(&game, &game_maze);

    PacControlConfig config = {
        .mode = CONTROL_MINIMAX,
        .minimax_depth = 2,
        .human_input = DIR_NONE,
    };
    int initial_pellets = pellets_remaining(&game, &game_maze);
    for (int tick = 0; tick < 25; tick++)
    {
        Direction pac_move = get_pac_move(&game, &game_maze, &game_dm,
                                          &weights, &config);
        apply_move(&game_maze, &game, 0, pac_move);
        for (uint8_t ghost = 0; ghost < game.n_ghosts; ghost++)
        {
            if (game.ghost_pos[ghost] == game.pac_pos)
            {
                game.pac_dead = 1;
                break;
            }
        }
        if (game.pac_dead)
            break;
    }
    if (initial_pellets - pellets_remaining(&game, &game_maze) < 3)
    {
        puts("FAIL: minimax made too little pellet progress in 25 moves");
        bfs_free_distance_matrix(&game_dm);
        maze_free(&game_maze);
        return 1;
    }

    bfs_free_distance_matrix(&game_dm);
    maze_free(&game_maze);
    puts("evaluation tests passed");
    return 0;
}
