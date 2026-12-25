#ifndef MINIMAX_H
#define MINIMAX_H

#include "state.h"
#include "maze.h"
#include "bfs.h"
#include "eval.h"

typedef struct {
    uint32_t nodes_expanded;   /* Réinitialisé avant chaque appel de premier niveau. */
    int      use_alpha_beta;   /* 0 = minimax simple, 1 = alpha-bêta avec tri des coups. */
    int      print_tree;       /* Affiche l'arbre de recherche en ASCII. */
} SearchStats;

/* Renvoie l'évaluation du meilleur coup de `agent` à la racine et écrit ce
 * coup dans *out_move (ignoré si NULL). En cas d'égalité, le choix est
 * déterministe : la valeur d'énumération Direction la plus faible l'emporte.
 *
 * agent == 0             -> nœud max (Pac-Man)
 * agent entre 1 et n_ghosts -> nœud min, un fantôme par niveau (et non un
 *                              niveau min commun : chaque fantôme joue à son tour)
 * Les fantômes dont le délai est nul jouent par indice; après leur tour -> profondeur--
 * profondeur == 0 || pac_dead -> evaluate(st, ...)
 */
float minimax_decide(State st, const Maze *maze, const DistanceMatrix *dm,
                      const EvalWeights *weights, int depth,
                      SearchStats *stats, Direction *out_move);

/* Comme minimax_decide(), mais démarre la recherche avec l'agent indiqué. */
float minimax_decide_for_agent(State st, const Maze *maze, const DistanceMatrix *dm,
                               const EvalWeights *weights, int agent, int depth,
                               SearchStats *stats, Direction *out_move);

/* Fonction récursive interne, exposée aux tests de régression dans tests/
 * afin de fixer directement la profondeur et l'agent, sans passer par
 * la fonction d'enveloppe à la racine. */
float minimax(State st, const Maze *maze, const DistanceMatrix *dm,
              const EvalWeights *weights, int agent, int depth,
              float alpha, float beta, SearchStats *stats, Direction *out_move);

#endif /* Fin de garde MINIMAX_H. */
