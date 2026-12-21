#include "minimax.h"
#include <float.h>

float minimax_decide(State st, const Maze *maze, const DistanceMatrix *dm,
                      const EvalWeights *weights, int depth,
                      SearchStats *stats, Direction *out_move) {
    return minimax_decide_for_agent(st, maze, dm, weights, 0, depth, stats, out_move);
}

float minimax_decide_for_agent(State st, const Maze *maze, const DistanceMatrix *dm,
                                const EvalWeights *weights, int agent, int depth,
                                SearchStats *stats, Direction *out_move) {
    stats->nodes_expanded = 0;
    return minimax(st, maze, dm, weights, agent, depth, -FLT_MAX, FLT_MAX, stats, out_move);
}

float minimax(State st, const Maze *maze, const DistanceMatrix *dm,
              const EvalWeights *weights, int agent, int depth,
              float alpha, float beta, SearchStats *stats, Direction *out_move) {
    stats->nodes_expanded++;

    if (depth == 0 || st.pac_dead) {
        return evaluate(&st, maze, dm, weights);
    }

    Direction moves[4];
    int n = legal_moves(maze, &st, agent, moves);
    if (n == 0) {
        return evaluate(&st, maze, dm, weights);
    }

    int next_agent = agent + 1;
    int next_depth = depth;
    if (next_agent > st.n_ghosts) {
        next_agent = 0;
        next_depth = depth - 1;
    }

    Direction best_move = moves[0];

    if (agent == 0) {
        /* max node */
        float best = -FLT_MAX;
        for (int i = 0; i < n; i++) {
            State succ = st;
            apply_move(maze, &succ, agent, moves[i]);
            float value = minimax(succ, maze, dm, weights, next_agent, next_depth,
                                   alpha, beta, stats, NULL);
            if (value > best) {
                best = value;
                best_move = moves[i];
            }
            if (stats->use_alpha_beta) {
                if (best > alpha) alpha = best;
                if (best >= beta) break;   /* max node cutoff: value >= beta */
            }
        }
        if (out_move) *out_move = best_move;
        return best;
    } else {
        /* min node: one ghost per layer, NOT a joint move over all ghosts */
        float best = FLT_MAX;
        for (int i = 0; i < n; i++) {
            State succ = st;
            apply_move(maze, &succ, agent, moves[i]);
            float value = minimax(succ, maze, dm, weights, next_agent, next_depth,
                                   alpha, beta, stats, NULL);
            if (value < best) {
                best = value;
                best_move = moves[i];
            }
            if (stats->use_alpha_beta) {
                if (best < beta) beta = best;
                if (best <= alpha) break;  /* min node cutoff: value <= alpha */
            }
        }
        if (out_move) *out_move = best_move;
        return best;
    }
}
