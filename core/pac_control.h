#ifndef PAC_CONTROL_H
#define PAC_CONTROL_H

#include "state.h"
#include "maze.h"
#include "bfs.h"
#include "eval.h"

typedef enum {
    CONTROL_HUMAN,      /* Direction fournie par render/input.c. */
    CONTROL_GREEDY,     /* BFS vers la pastille la plus proche, pour les simulations rapides. */
    CONTROL_MINIMAX     /* Recherche à profondeur limitée, nœud max, pour la démo de l'IA. */
} PacControl;

typedef struct {
    PacControl mode;
    int        minimax_depth;   /* Utilisée uniquement si mode == CONTROL_MINIMAX. */
    Direction  human_input;     /* Entrée brute de get_pac_move en mode humain. */
} PacControlConfig;

typedef struct {
    Direction direction;
    Direction buffered_direction;
    uint32_t  buffered_at_ms;
} PacTurnBuffer;

/* Applique immédiatement la nouvelle entrée si elle est légale; sinon, la
 * mémorise jusqu'à ce qu'elle le devienne ou que buffer_ms soit écoulé. */
void pac_turn_buffer_input(PacTurnBuffer *buffer, const Maze *maze,
                           const State *st, Direction input, uint32_t now_ms);
Direction pac_turn_buffer_update(PacTurnBuffer *buffer, const Maze *maze,
                                 const State *st, uint32_t now_ms,
                                 uint32_t buffer_ms);

/* Renvoie un coup selon le mode de contrôle choisi. La boucle du jeu utilise
 * les fonctions de mémorisation ci-dessus pour les entrées SDL; la simulation
 * utilise les modes d'IA. */
Direction get_pac_move(const State *st, const Maze *maze, const DistanceMatrix *dm,
                        const EvalWeights *weights, const PacControlConfig *cfg);

#endif /* Fin de garde PAC_CONTROL_H. */
