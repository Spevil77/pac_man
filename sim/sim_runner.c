#include "sim_runner.h"
#include "../core/game_rules.h"
#include "../core/minimax.h"
#include "../core/pac_control.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define SIM_LOGIC_TICK_MS 200u
#define SIM_GHOST_UNLOCK_INTERVAL_MS 3000u
#define SIM_MAX_TICKS 10000

typedef struct
{
    uint64_t state;
} SimRng;

typedef struct
{
    int pac_won;
    int pac_died;
    int timed_out;
    int randomized_moves;
    int randomized_ghost_moves;
    long score;
} GameResult;

typedef struct
{
    const Maze *maze;
    const DistanceMatrix *dm;
    const EvalWeights *weights;
    const SimConfig *config;
#ifdef _WIN32
    volatile LONG next_game;
#else
    int next_game;
#endif
} SimBatch;

typedef struct
{
    SimBatch *batch;
    SimResult partial;
} SimWorker;

static uint64_t sim_rng_next(SimRng *rng)
{
    uint64_t value = (rng->state += UINT64_C(0x9e3779b97f4a7c15));
    value = (value ^ (value >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    value = (value ^ (value >> 27)) * UINT64_C(0x94d049bb133111eb);
    return value ^ (value >> 31);
}

static double sim_rng_unit(SimRng *rng)
{
    return (double)(sim_rng_next(rng) >> 11) * (1.0 / 9007199254740992.0);
}

static uint32_t sim_rng_bounded(SimRng *rng, uint32_t bound)
{
    uint64_t bound64 = bound;
    uint64_t threshold = (UINT64_C(0) - bound64) % bound64;
    uint64_t value;
    do
    {
        value = sim_rng_next(rng);
    } while (value < threshold);
    return (uint32_t)(value % bound64);
}

static void reset_state(State *st, const Maze *maze)
{
    memset(st, 0, sizeof *st);
    st->pac_pos = maze->pac_spawn;
    st->n_ghosts = maze->n_ghost_spawns;
    for (uint8_t ghost = 0; ghost < st->n_ghosts; ghost++)
        st->ghost_pos[ghost] = maze->ghost_spawn[ghost];
    for (uint16_t tile = 0; tile < maze->n_tiles; tile++)
    {
        st->pellets[tile] = maze->has_pellet[tile];
        st->pellets_remaining += maze->has_pellet[tile] != 0;
    }
}

static Direction choose_greedy_pac_move(const State *st, const Maze *maze,
                                        const DistanceMatrix *dm,
                                        const EvalWeights *weights,
                                        const PacControlConfig *pac_cfg,
                                        double epsilon, SimRng *rng,
                                        int *randomized)
{
    Direction greedy = get_pac_move(st, maze, dm, weights, pac_cfg);
    Direction legal[4];
    int n_legal = legal_moves(maze, st, 0, legal);
    *randomized = 0;
    if (epsilon == 0.0 || n_legal <= 1 ||
        sim_rng_unit(rng) >= epsilon)
    {
        return greedy;
    }

    Direction alternatives[3];
    int n_alternatives = 0;
    for (int i = 0; i < n_legal; i++)
    {
        if (legal[i] != greedy)
            alternatives[n_alternatives++] = legal[i];
    }
    if (n_alternatives == 0)
        return greedy;

    *randomized = 1;
    return alternatives[sim_rng_bounded(rng, (uint32_t)n_alternatives)];
}

static Direction greedy_ghost_move(const State *st, const Maze *maze,
                                   const DistanceMatrix *dm, int agent,
                                   int randomize_ties, SimRng *rng,
                                   int *randomized)
{
    Direction moves[4];
    int n_moves = legal_moves(maze, st, agent, moves);
    Direction best_moves[4];
    int n_best = 0;
    uint16_t best_distance = UINT16_MAX;
    *randomized = 0;

    for (int i = 0; i < n_moves; i++)
    {
        State successor = *st;
        apply_move(maze, &successor, agent, moves[i]);
        uint16_t destination = successor.ghost_pos[agent - 1];
        if (destination == st->ghost_pos[agent - 1])
            continue;

        uint16_t distance = bfs_distance(dm, destination, st->pac_pos);
        if (distance < best_distance)
        {
            best_distance = distance;
            best_moves[0] = moves[i];
            n_best = 1;
        }
        else if (distance == best_distance)
        {
            best_moves[n_best++] = moves[i];
        }
    }

    if (n_best == 0)
        return DIR_NONE;
    if (randomize_ties && n_best > 1)
    {
        *randomized = 1;
        return best_moves[sim_rng_bounded(rng, (uint32_t)n_best)];
    }

    Direction best_move = best_moves[0];
    for (int i = 1; i < n_best; i++)
    {
        if (best_moves[i] < best_move)
            best_move = best_moves[i];
    }
    return best_move;
}

static GameResult run_game(const Maze *maze, const DistanceMatrix *dm,
                           const EvalWeights *weights,
                           const SimConfig *config, int game_index)
{
    GameResult result = {0};
    SimRng rng = {
        .state = (uint64_t)config->seed +
                 (uint64_t)(game_index + 1) * UINT64_C(0x9e3779b97f4a7c15),
    };
    State st;
    reset_state(&st, maze);

    PacControlConfig pac_cfg = {
        .mode = config->pac_mode == SIM_PAC_MINIMAX
                    ? CONTROL_MINIMAX
                    : CONTROL_GREEDY,
        .minimax_depth = config->pac_depth,
        .human_input = DIR_NONE,
    };
    SearchStats ghost_stats = {0};
    ghost_stats.use_alpha_beta = 1;

    int tick = 0;
    while (!st.pac_dead && st.pellets_remaining > 0 &&
           tick < SIM_MAX_TICKS)
    {
        State before = st;
        int randomized = 0;
        Direction pac_dir;
        if (config->pac_mode == SIM_PAC_GREEDY)
        {
            pac_dir = choose_greedy_pac_move(
                &st, maze, dm, weights, &pac_cfg, config->epsilon, &rng,
                &randomized);
            result.randomized_moves += randomized;
        }
        else
        {
            SearchStats pac_stats = {0};
            pac_stats.use_alpha_beta = 1;
            minimax_decide_with_ghost_unlocks(
                st, maze, dm, weights, config->pac_depth,
                (uint32_t)tick + 1,
                SIM_LOGIC_TICK_MS, SIM_GHOST_UNLOCK_INTERVAL_MS,
                &pac_stats, &pac_dir);
        }
        apply_move(maze, &st, 0, pac_dir);
        if (check_lose(&st, &before) || st.pellets_remaining == 0)
            break;

        for (int agent = 1; agent <= st.n_ghosts; agent++)
        {
            uint32_t elapsed_ms = ((uint32_t)tick + 1) * SIM_LOGIC_TICK_MS;
            if (elapsed_ms <
                (uint32_t)agent * SIM_GHOST_UNLOCK_INTERVAL_MS)
            {
                break;
            }

            Direction ghost_dir = DIR_NONE;
            if (config->ghost_mode == SIM_GHOST_MINIMAX)
            {
                minimax_decide_for_agent(st, maze, dm, weights, agent,
                                         config->ghost_depth, &ghost_stats,
                                         &ghost_dir);
            }
            else
            {
                int randomized_tie = 0;
                ghost_dir = greedy_ghost_move(
                    &st, maze, dm, agent, config->randomize_ghost_ties,
                    &rng, &randomized_tie);
                result.randomized_ghost_moves += randomized_tie;
            }
            apply_move(maze, &st, agent, ghost_dir);
        }
        if (check_lose(&st, &before))
            break;
        tick++;
    }

    result.score = st.score;
    result.pac_died = st.pac_dead;
    result.pac_won = !st.pac_dead && st.pellets_remaining == 0;
    result.timed_out = !result.pac_died && !result.pac_won;
    return result;
}

static int claim_next_game(SimBatch *batch, int *game_index)
{
#ifdef _WIN32
    LONG index = InterlockedIncrement(&batch->next_game) - 1;
#else
    int index = batch->next_game++;
#endif
    if (index >= batch->config->n_games)
        return 0;
    *game_index = (int)index;
    return 1;
}

static void add_game_result(SimResult *total, const GameResult *game)
{
    total->games_played++;
    total->pac_wins += game->pac_won;
    total->pac_deaths += game->pac_died;
    total->timeouts += game->timed_out;
    total->randomized_moves += game->randomized_moves;
    total->randomized_ghost_moves += game->randomized_ghost_moves;
    total->total_score += game->score;
}

static void run_worker(SimWorker *worker)
{
    int game_index;
    while (claim_next_game(worker->batch, &game_index))
    {
        GameResult game = run_game(worker->batch->maze, worker->batch->dm,
                                   worker->batch->weights,
                                   worker->batch->config, game_index);
        add_game_result(&worker->partial, &game);
    }
}

#ifdef _WIN32
static DWORD WINAPI sim_worker_entry(LPVOID context)
{
    run_worker((SimWorker *)context);
    return 0;
}

static int wait_for_workers(HANDLE *threads, int count)
{
    int success = 1;
    for (int offset = 0; offset < count; offset += MAXIMUM_WAIT_OBJECTS)
    {
        DWORD group_count = (DWORD)(count - offset);
        if (group_count > MAXIMUM_WAIT_OBJECTS)
            group_count = MAXIMUM_WAIT_OBJECTS;
        DWORD wait_result = WaitForMultipleObjects(
            group_count, threads + offset, TRUE, INFINITE);
        if (wait_result == WAIT_FAILED)
        {
            success = 0;
            fprintf(stderr, "WaitForMultipleObjects failed: %lu\n",
                    (unsigned long)GetLastError());
            for (DWORD i = 0; i < group_count; i++)
                WaitForSingleObject(threads[offset + (int)i], INFINITE);
        }
    }
    return success;
}
#endif

int sim_run_batch(const Maze *maze, const DistanceMatrix *dm,
                  const EvalWeights *weights, const SimConfig *config,
                  SimResult *result)
{
    if (!maze || !dm || !weights || !config || !result ||
        config->n_games <= 0 || config->threads < 0)
    {
        fprintf(stderr, "Invalid simulation configuration\n");
        return 0;
    }

    int auto_threads = config->threads == 0;
    int worker_count = config->threads;
    if (worker_count == 0)
    {
#ifdef _WIN32
        SYSTEM_INFO system_info;
        GetSystemInfo(&system_info);
        worker_count = (int)system_info.dwNumberOfProcessors;
#else
        worker_count = 1;
#endif
    }
    if (worker_count > config->n_games)
        worker_count = config->n_games;
    if (worker_count > SIM_MAX_THREADS)
    {
        if (auto_threads)
            worker_count = SIM_MAX_THREADS;
        else
        {
            fprintf(stderr, "threads must not exceed %d\n", SIM_MAX_THREADS);
            return 0;
        }
    }
    if (worker_count < 1)
        worker_count = 1;

    SimBatch batch = {
        .maze = maze,
        .dm = dm,
        .weights = weights,
        .config = config,
        .next_game = 0,
    };
    SimWorker *workers = calloc((size_t)worker_count, sizeof *workers);
    if (!workers)
    {
        perror("sim_run_batch: worker allocation failed");
        return 0;
    }
    for (int i = 0; i < worker_count; i++)
        workers[i].batch = &batch;

#ifdef _WIN32
    HANDLE *threads = calloc((size_t)worker_count, sizeof *threads);
    if (!threads)
    {
        perror("sim_run_batch: thread handle allocation failed");
        free(workers);
        return 0;
    }

    int started = 0;
    for (; started < worker_count; started++)
    {
        threads[started] = CreateThread(NULL, 0, sim_worker_entry,
                                        &workers[started], 0, NULL);
        if (!threads[started])
        {
            fprintf(stderr, "CreateThread failed: %lu\n",
                    (unsigned long)GetLastError());
            break;
        }
    }
    if (started != worker_count)
    {
        if (started > 0)
            wait_for_workers(threads, started);
        for (int i = 0; i < started; i++)
            CloseHandle(threads[i]);
        free(threads);
        free(workers);
        return 0;
    }

    int waited = wait_for_workers(threads, worker_count);
    for (int i = 0; i < worker_count; i++)
        CloseHandle(threads[i]);
    free(threads);
    if (!waited)
    {
        free(workers);
        return 0;
    }
#else
    run_worker(&workers[0]);
#endif

    memset(result, 0, sizeof *result);
    for (int i = 0; i < worker_count; i++)
    {
        result->games_played += workers[i].partial.games_played;
        result->pac_wins += workers[i].partial.pac_wins;
        result->pac_deaths += workers[i].partial.pac_deaths;
        result->timeouts += workers[i].partial.timeouts;
        result->randomized_moves += workers[i].partial.randomized_moves;
        result->randomized_ghost_moves +=
            workers[i].partial.randomized_ghost_moves;
        result->total_score += workers[i].partial.total_score;
    }
    result->threads_used = worker_count;
    free(workers);
    return 1;
}
