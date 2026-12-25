#ifndef EVAL_H
#define EVAL_H

#include "state.h"
#include "maze.h"
#include "bfs.h"

/* Les poids sont définis ici; leur réglage par simulation ne concerne que
 * ce fichier et cette structure. */
typedef struct
{
    float w_ghost_proximity;     /* Valeur par défaut : +0,2. */
    float w_pac_food_distance;   /* Valeur par défaut : -2,0. */
    float w_pac_reachable_count; /* Valeur par défaut : -3,0. */
    float w_scared_ticks;        /* Valeur par défaut : +1,5. */
    float w_pellets_remaining;   /* Valeur par défaut : -2,0. */
    float w_flanking;            /* Valeur par défaut : +1,0; pénalise la variance des distances des fantômes. */
} EvalWeights;

EvalWeights eval_default_weights(void);

/* Évalue la situation du point de vue de Pac-Man : un score élevé lui est
 * favorable et un score faible favorise les fantômes. Utilise `dm` pour les
 * distances; la matrice doit être construite au préalable. */
float evaluate(const State *st, const Maze *maze, const DistanceMatrix *dm,
               const EvalWeights *weights);

#endif /* Fin de garde EVAL_H. */
