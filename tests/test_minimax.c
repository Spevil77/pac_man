#include "../core/state.h"
#include "../core/maze.h"
#include "../core/bfs.h"
#include "../core/eval.h"
#include "../core/minimax.h"
#include <stdio.h>
#include <math.h>

/* Per Phase 5: fix a seed, fix a position, assert the returned root value at
 * each depth is unchanged after every refactor. Build/run: `make test`.
 * This is NOT a unit test framework -- just asserts + printf, intentionally
 * simple so it has zero dependencies beyond core/. */

static int almost_equal(float a, float b) { return fabsf(a - b) < 1e-3f; }

int main(void)
{
    int walls[25] = {
        1, 1, 1, 1, 1,
        1, 0, 0, 0, 1,
        1, 0, 0, 0, 1,
        1, 0, 0, 0, 1,
        1, 1, 1, 1, 1
    };
    int maze_pellets[25] = {0};
    Maze maze = {
        .width = 5,
        .height = 5,
        .is_wall = walls,
        .has_pellet = maze_pellets,
        .n_tiles = 25
    };

    DistanceMatrix dm = {0};
    if (!bfs_build_distance_matrix(&maze, &dm)) return 1;

    EvalWeights weights = eval_default_weights();

    State st = {
        .pac_pos = 12,
        .ghost_pos = {6, 8},
        .pellets = {[7] = 1, [11] = 1, [13] = 1, [17] = 1},
        .pellets_remaining = 4,
        .n_ghosts = 2
    };

    SearchStats stats = {0};
    stats.use_alpha_beta = 0;

    /* Pinned values for the fixed 5x5 fixture above. */
    float expected_depth1 = -15.775f;
    float expected_depth2 = -100000.0f;

    int failures = 0;

    float v1 = minimax_decide(st, &maze, &dm, &weights, 1, &stats, NULL);
    if (!almost_equal(v1, expected_depth1))
    {
        printf("FAIL depth=1: got %f expected %f\n", v1, expected_depth1);
        failures++;
    }

    Direction plain_move = DIR_NONE;
    float v2 = minimax_decide(st, &maze, &dm, &weights, 2, &stats,
                              &plain_move);
    if (!almost_equal(v2, expected_depth2))
    {
        printf("FAIL depth=2: got %f expected %f\n", v2, expected_depth2);
        failures++;
    }
    uint32_t plain_nodes = stats.nodes_expanded;

    /* Also assert plain minimax and alpha-beta agree on the root value --
     * they must, alpha-beta only prunes, never changes the result. */
    stats.use_alpha_beta = 1;
    Direction alpha_beta_move = DIR_NONE;
    float v2_ab = minimax_decide(st, &maze, &dm, &weights, 2, &stats,
                                 &alpha_beta_move);
    if (!almost_equal(v2, v2_ab))
    {
        printf("FAIL alpha-beta mismatch: plain=%f alpha_beta=%f\n", v2, v2_ab);
        failures++;
    }
    State last_pellet = {
        .pac_pos = 12,
        .ghost_pos = {8},
        .pellets = {[13] = 1},
        .pellets_remaining = 1,
        .n_ghosts = 1
    };
    Direction winning_move = DIR_NONE;
    float winning_score = minimax_decide(
        last_pellet, &maze, &dm, &weights, 1, &stats, &winning_move);
    if (!almost_equal(winning_score, 100000.0f) ||
        winning_move != DIR_RIGHT)
    {
        printf("FAIL minimax missed immediate pellet-clear win: score=%f move=%d\n",
               winning_score, winning_move);
        failures++;
    }
    State scheduled_state = {
        .pac_pos = 12,
        .ghost_pos = {8},
        .pellets = {[7] = 1, [11] = 1, [13] = 1, [17] = 1},
        .pellets_remaining = 4,
        .n_ghosts = 1
    };
    SearchStats locked_stats = {0};
    Direction locked_move = DIR_NONE;
    minimax_decide_with_ghost_unlocks(
        scheduled_state, &maze, &dm, &weights, 1, 0, 200, 3000,
        &locked_stats, &locked_move);
    SearchStats all_active_stats = {0};
    Direction all_active_move = DIR_NONE;
    float all_active_value = minimax_decide(
        scheduled_state, &maze, &dm, &weights, 1, &all_active_stats,
        &all_active_move);
    if (locked_stats.nodes_expanded >= all_active_stats.nodes_expanded)
    {
        printf("FAIL scheduled search moved a locked ghost\n");
        failures++;
    }

    SearchStats unlocked_stats = {0};
    Direction unlocked_move = DIR_NONE;
    float unlocked_value = minimax_decide_with_ghost_unlocks(
        scheduled_state, &maze, &dm, &weights, 1, 15, 200, 3000,
        &unlocked_stats, &unlocked_move);
    if (!almost_equal(unlocked_value, all_active_value) ||
        unlocked_move != all_active_move)
    {
        printf("FAIL scheduled search ignored an unlocked ghost\n");
        failures++;
    }
    if (plain_move != alpha_beta_move)
    {
        printf("FAIL alpha-beta move mismatch: plain=%d alpha-beta=%d\n",
               plain_move, alpha_beta_move);
        failures++;
    }
    if (stats.nodes_expanded >= plain_nodes)
    {
        printf("FAIL alpha-beta did not reduce nodes: plain=%u alpha-beta=%u\n",
               (unsigned)plain_nodes, (unsigned)stats.nodes_expanded);
        failures++;
    }
    else
    {
        printf("depth=2 expanded nodes: plain=%u alpha-beta=%u\n",
               (unsigned)plain_nodes, (unsigned)stats.nodes_expanded);
    }

    bfs_free_distance_matrix(&dm);

    if (failures)
    {
        printf("%d regression test(s) FAILED\n", failures);
        return 1;
    }
    printf("all regression tests passed\n");
    return 0;
}
