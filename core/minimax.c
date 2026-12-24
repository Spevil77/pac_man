#include "minimax.h"
#include "eval.h"
#include "maze.h"
#include "state.h"
#include "bfs.h"
#include "game_rules.h"
#include <float.h>
#include <stdio.h>
#include <stddef.h>

static const char *direction_name(Direction direction)
{
    switch (direction)
    {
    case DIR_UP:
        return "UP";
    case DIR_DOWN:
        return "DOWN";
    case DIR_LEFT:
        return "LEFT";
    case DIR_RIGHT:
        return "RIGHT";
    case DIR_NONE:
    default:
        return "NONE";
    }
}

static void print_tree_node(const State *st, int agent, int depth, int level,
                            Direction via_move, int is_leaf, float value)
{
    for (int i = 0; i < level; i++)
        printf("|   ");
    if (level == 0)
        printf("ROOT ");
    else
        printf("|-- %s -> ", direction_name(via_move));

    if (agent == 0)
        printf("MAX Pac-Man at tile %u", (unsigned)st->pac_pos);
    else
        printf("MIN ghost %d at tile %u", agent,
               (unsigned)st->ghost_pos[agent - 1]);
    printf(" (depth %d)", depth);

    if (is_leaf)
        printf(" [eval %.2f]", value);
    putchar('\n');
}

static float minimax_impl(State st, const Maze *maze, const DistanceMatrix *dm,
                          const EvalWeights *weights, int agent, int depth,
                          float alpha, float beta, SearchStats *stats,
                          Direction *out_move, int level, Direction via_move)
{
    stats->nodes_expanded++;

    check_lose(&st, &st); /* mark pac_dead if a ghost is on the same tile */
    if (depth == 0 || st.pac_dead)
    {
        float value = evaluate(&st, maze, dm, weights);
        if (stats->print_tree)
            print_tree_node(&st, agent, depth, level, via_move, 1, value);
        return value;
    }

    Direction moves[4];
    int n = legal_moves(maze, &st, agent, moves);
    if (n == 0)
    {
        float value = evaluate(&st, maze, dm, weights);
        if (stats->print_tree)
            print_tree_node(&st, agent, depth, level, via_move, 1, value);
        return value;
    }

    if (stats->print_tree)
        print_tree_node(&st, agent, depth, level, via_move, 0, 0.0f);

    int next_agent = agent + 1;
    int next_depth = depth;
    if (next_agent > st.n_ghosts)
    {
        next_agent = 0;
        next_depth = depth - 1;
    }

    Direction best_move = moves[0];

    if (agent == 0)
    {
        float best = -FLT_MAX;
        for (int i = 0; i < n; i++)
        {
            State succ = st;
            apply_move(maze, &succ, agent, moves[i]);
            check_lose(&succ, &st); /* mark pac_dead if a ghost is on the same tile */
            float value = minimax_impl(succ, maze, dm, weights, next_agent,
                                       next_depth, alpha, beta, stats, NULL,
                                       level + 1, moves[i]);
            if (value > best)
            {
                best = value;
                best_move = moves[i];
            }
            if (stats->use_alpha_beta)
            {
                if (best > alpha)
                    alpha = best;
                if (best >= beta)
                    break;
            }
        }
        if (out_move)
            *out_move = best_move;
        return best;
    }
    else
    {
        float best = FLT_MAX;
        for (int i = 0; i < n; i++)
        {
            State succ = st;
            apply_move(maze, &succ, agent, moves[i]);
            check_lose(&succ, &st); /* mark pac_dead if a ghost is on the same tile */
            float value = minimax_impl(succ, maze, dm, weights, next_agent,
                                       next_depth, alpha, beta, stats, NULL,
                                       level + 1, moves[i]);
            if (value < best)
            {
                best = value;
                best_move = moves[i];
            }
            if (stats->use_alpha_beta)
            {
                if (best < beta)
                    beta = best;
                if (best <= alpha)
                    break;
            }
        }
        if (out_move)
            *out_move = best_move;
        return best;
    }
}

float minimax_decide(State st, const Maze *maze, const DistanceMatrix *dm,
                     const EvalWeights *weights, int depth,
                     SearchStats *stats, Direction *out_move)
{
    return minimax_decide_for_agent(st, maze, dm, weights, 0, depth, stats, out_move);
}

float minimax_decide_for_agent(State st, const Maze *maze, const DistanceMatrix *dm,
                               const EvalWeights *weights, int agent, int depth,
                               SearchStats *stats, Direction *out_move)
{
    stats->nodes_expanded = 0;
    return minimax_impl(st, maze, dm, weights, agent, depth, -FLT_MAX,
                        FLT_MAX, stats, out_move, 0, DIR_NONE);
}

float minimax(State st, const Maze *maze, const DistanceMatrix *dm,
              const EvalWeights *weights, int agent, int depth,
              float alpha, float beta, SearchStats *stats, Direction *out_move)
{
    return minimax_impl(st, maze, dm, weights, agent, depth, alpha, beta,
                        stats, out_move, 0, DIR_NONE);
}
