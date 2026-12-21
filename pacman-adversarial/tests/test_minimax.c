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
    Maze maze = {0};
    maze_load_from_file(&maze, "pacman-adversarial\\assets\\maze.txt"); /* small fixed layout */

    DistanceMatrix dm = {0};
    bfs_build_distance_matrix(&maze, &dm);

    EvalWeights weights = eval_default_weights();

    State st = {0}; /* TODO: hardcode a fixed pac/ghost/pellet layout here,
                        not loaded from the maze, so this test never depends
                        on maze_load_from_file's eventual implementation */

    SearchStats stats = {0};
    stats.use_alpha_beta = 0;

    /* TODO: once minimax/eval are implemented, replace 0.0f with the actual
     * known-good values from a first correct run, and keep them pinned. */
    float expected_depth1 = 0.0f;
    float expected_depth2 = 0.0f;

    int failures = 0;

    float v1 = minimax_decide(st, &maze, &dm, &weights, 1, &stats, NULL);
    if (!almost_equal(v1, expected_depth1))
    {
        printf("FAIL depth=1: got %f expected %f\n", v1, expected_depth1);
        failures++;
    }

    float v2 = minimax_decide(st, &maze, &dm, &weights, 2, &stats, NULL);
    if (!almost_equal(v2, expected_depth2))
    {
        printf("FAIL depth=2: got %f expected %f\n", v2, expected_depth2);
        failures++;
    }

    /* Also assert plain minimax and alpha-beta agree on the root value --
     * they must, alpha-beta only prunes, never changes the result. */
    stats.use_alpha_beta = 1;
    float v2_ab = minimax_decide(st, &maze, &dm, &weights, 2, &stats, NULL);
    if (!almost_equal(v2, v2_ab))
    {
        printf("FAIL alpha-beta mismatch: plain=%f alpha_beta=%f\n", v2, v2_ab);
        failures++;
    }

    bfs_free_distance_matrix(&dm);
    maze_free(&maze);

    if (failures)
    {
        printf("%d regression test(s) FAILED\n", failures);
        return 1;
    }
    printf("all regression tests passed\n");
    return 0;
}
