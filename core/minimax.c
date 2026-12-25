#include "minimax.h"
#include "eval.h"
#include "maze.h"
#include "state.h"
#include "bfs.h"
#include "game_rules.h"
#include <float.h>
#include <stdio.h>
#include <stddef.h>

/* Le rôle attribué à chaque fantôme racine doit peser davantage que
 * l'évaluation commune. */
#define GHOST_ROLE_BIAS 8.0f
#define PAC_WIN_SCORE 100000.0f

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

static int ghost_is_nearest(const State *st, const DistanceMatrix *dm, int agent)
{
    int nearest_agent = 0;
    uint16_t nearest_distance = UINT16_MAX;
    for (int i = 0; i < st->n_ghosts; i++)
    {
        if (st->ghost_scared[i] > 0)
            continue;
        uint16_t distance = bfs_distance(dm, st->pac_pos, st->ghost_pos[i]);
        if (distance < nearest_distance)
        {
            nearest_distance = distance;
            nearest_agent = i + 1;
        }
    }
    return nearest_agent == agent;
}

static float ghost_role_adjustment(const State *st, const Maze *maze,
                                   const DistanceMatrix *dm, int agent,
                                   int is_chaser)
{
    uint16_t ghost_pos = st->ghost_pos[agent - 1];
    if (st->ghost_scared[agent - 1] > 0)
        return 0.0f;
    if (is_chaser)
    {
        uint16_t distance = bfs_distance(dm, ghost_pos, st->pac_pos);
        return distance == UINT16_MAX ? 0.0f : GHOST_ROLE_BIAS * distance;
    }

    int chaser = 0;
    uint16_t chaser_distance = UINT16_MAX;
    for (int i = 0; i < st->n_ghosts; i++)
    {
        if (i == agent - 1)
            continue;
        if (st->ghost_scared[i] > 0)
            continue;
        uint16_t distance = bfs_distance(dm, st->pac_pos, st->ghost_pos[i]);
        if (distance < chaser_distance)
        {
            chaser_distance = distance;
            chaser = i;
        }
    }
    if (chaser_distance == UINT16_MAX)
        return 0.0f;

    static const int dx[] = {0, 1, 0, -1};
    static const int dy[] = {-1, 0, 1, 0};
    uint8_t pac_x, pac_y, chaser_x, chaser_y;
    tile_xy(maze, st->pac_pos, &pac_x, &pac_y);
    tile_xy(maze, st->ghost_pos[chaser], &chaser_x, &chaser_y);

    int found_target = 0;
    int best_opposition = 0;
    uint16_t best_distance = UINT16_MAX;
    for (int direction = 0; direction < 4; direction++)
    {
        int x = (int)pac_x + dx[direction];
        int y = (int)pac_y + dy[direction];
        if (x < 0 || x >= maze->width || y < 0 || y >= maze->height)
            continue;

        uint16_t target = tile_index(maze, (uint8_t)x, (uint8_t)y);
        if (maze->is_wall[target])
            continue;

        int occupied = 0;
        for (int i = 0; i < st->n_ghosts; i++)
        {
            if (i != agent - 1 && st->ghost_pos[i] == target)
            {
                occupied = 1;
                break;
            }
        }
        if (occupied)
            continue;

        uint16_t distance = bfs_distance(dm, ghost_pos, target);
        if (distance == UINT16_MAX)
            continue;

        int opposition =
            ((int)chaser_x - (int)pac_x) * dx[direction] +
            ((int)chaser_y - (int)pac_y) * dy[direction];
        if (!found_target || opposition < best_opposition ||
            (opposition == best_opposition && distance < best_distance))
        {
            found_target = 1;
            best_distance = distance;
            best_opposition = opposition;
        }
    }

    return best_distance == UINT16_MAX
               ? 0.0f
               : GHOST_ROLE_BIAS * best_distance;
}

static int next_active_agent(const State *st, int agent)
{
    for (int candidate = agent + 1; candidate <= st->n_ghosts; candidate++)
    {
        if (st->ghost_wait_ticks[candidate - 1] == 0)
            return candidate;
    }
    return 0;
}

static float minimax_impl(State st, const Maze *maze, const DistanceMatrix *dm,
                          const EvalWeights *weights, int agent, int depth,
                          float alpha, float beta, SearchStats *stats,
                          Direction *out_move, int level, Direction via_move,
                          int controlled_agent, int controlled_is_chaser)
{
    stats->nodes_expanded++;

    check_lose(&st, &st, maze);
    if (st.pac_dead)
    {
        float value = evaluate(&st, maze, dm, weights);
        if (stats->print_tree)
            print_tree_node(&st, agent, depth, level, via_move, 1, value);
        return value;
    }

    if (st.pellets_remaining == 0)
    {
        if (stats->print_tree)
            print_tree_node(&st, agent, depth, level, via_move, 1,
                            PAC_WIN_SCORE);
        return PAC_WIN_SCORE;
    }

    if (depth == 0)
    {
        float value = evaluate(&st, maze, dm, weights);
        if (controlled_agent > 0 && controlled_agent <= st.n_ghosts)
        {
            value += ghost_role_adjustment(&st, maze, dm, controlled_agent,
                                           controlled_is_chaser);
        }
        if (stats->print_tree)
            print_tree_node(&st, agent, depth, level, via_move, 1, value);
        return value;
    }

    Direction moves[4];
    int original_order[4];
    int n = legal_moves_with_distances(maze, &st, agent, dm, moves);
    if (n == 0)
    {
        float value = evaluate(&st, maze, dm, weights);
        if (controlled_agent > 0 && controlled_agent <= st.n_ghosts)
        {
            value += ghost_role_adjustment(&st, maze, dm, controlled_agent,
                                           controlled_is_chaser);
        }
        if (stats->print_tree)
            print_tree_node(&st, agent, depth, level, via_move, 1, value);
        return value;
    }

    for (int i = 0; i < n; i++)
        original_order[i] = i;

    if (stats->use_alpha_beta && n > 1)
    {
        float move_scores[4];
        for (int i = 0; i < n; i++)
        {
            State succ = st;
            apply_move_with_distances(maze, &succ, agent, moves[i], dm);
            check_lose(&succ, &st, maze);
            move_scores[i] = evaluate(&succ, maze, dm, weights);
            if (!succ.pac_dead && controlled_agent > 0 &&
                controlled_agent <= succ.n_ghosts)
            {
                move_scores[i] += ghost_role_adjustment(
                    &succ, maze, dm, controlled_agent, controlled_is_chaser);
            }
        }

        for (int i = 1; i < n; i++)
        {
            Direction move = moves[i];
            float score = move_scores[i];
            int order = original_order[i];
            int j = i;
            while (j > 0 &&
                   (agent == 0 ? score > move_scores[j - 1]
                               : score < move_scores[j - 1]))
            {
                moves[j] = moves[j - 1];
                move_scores[j] = move_scores[j - 1];
                original_order[j] = original_order[j - 1];
                j--;
            }
            moves[j] = move;
            move_scores[j] = score;
            original_order[j] = order;
        }
    }

    if (stats->print_tree)
        print_tree_node(&st, agent, depth, level, via_move, 0, 0.0f);

    Direction best_move = moves[0];
    int best_order = original_order[0];

    if (agent == 0)
    {
        float best = -FLT_MAX;
        for (int i = 0; i < n; i++)
        {
            State succ = st;
            apply_move_with_distances(maze, &succ, agent, moves[i], dm);
            check_lose(&succ, &st, maze);
            int next_agent = next_active_agent(&succ, agent);
            int next_depth = depth;
            if (next_agent == 0)
            {
                next_depth--;
                update_scared(&succ);
                update_ghost_wait(&succ);
            }
            float value = minimax_impl(succ, maze, dm, weights, next_agent,
                                       next_depth, alpha, beta, stats, NULL,
                                       level + 1, moves[i], controlled_agent,
                                       controlled_is_chaser);
            if (value > best ||
                (value == best && original_order[i] < best_order))
            {
                best = value;
                best_move = moves[i];
                best_order = original_order[i];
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
            apply_move_with_distances(maze, &succ, agent, moves[i], dm);
            check_lose(&succ, &st, maze);
            int next_agent = next_active_agent(&succ, agent);
            int next_depth = depth;
            if (next_agent == 0)
            {
                next_depth--;
                update_scared(&succ);
                update_ghost_wait(&succ);
            }
            float value = minimax_impl(succ, maze, dm, weights, next_agent,
                                       next_depth, alpha, beta, stats, NULL,
                                       level + 1, moves[i], controlled_agent,
                                       controlled_is_chaser);
            if (value < best ||
                (value == best && original_order[i] < best_order))
            {
                best = value;
                best_move = moves[i];
                best_order = original_order[i];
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
    stats->nodes_expanded = 0;
    return minimax_impl(st, maze, dm, weights, 0, depth, -FLT_MAX,
                        FLT_MAX, stats, out_move, 0, DIR_NONE, 0, 0);
}

float minimax_decide_for_agent(State st, const Maze *maze, const DistanceMatrix *dm,
                               const EvalWeights *weights, int agent, int depth,
                               SearchStats *stats, Direction *out_move)
{
    stats->nodes_expanded = 0;
    int controlled_is_chaser = agent > 0 &&
                               agent <= st.n_ghosts &&
                               ghost_is_nearest(&st, dm, agent);
    return minimax_impl(st, maze, dm, weights, agent, depth, -FLT_MAX,
                        FLT_MAX, stats, out_move, 0, DIR_NONE, agent,
                        controlled_is_chaser);
}

float minimax(State st, const Maze *maze, const DistanceMatrix *dm,
              const EvalWeights *weights, int agent, int depth,
              float alpha, float beta, SearchStats *stats, Direction *out_move)
{
    return minimax_impl(st, maze, dm, weights, agent, depth, alpha, beta,
                        stats, out_move, 0, DIR_NONE, agent,
                        agent > 0 && agent <= st.n_ghosts &&
                            ghost_is_nearest(&st, dm, agent));
}
