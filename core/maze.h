#ifndef MAZE_H
#define MAZE_H

#include <stdint.h>
#include "state.h"

typedef struct DistanceMatrix DistanceMatrix;

/* Plan du labyrinthe et positions de départ, stockés sous forme d'indices
 * de cases en ordre ligne par ligne. */
typedef struct {
    uint8_t  width;
    uint8_t  height;
    int     *is_wall;        /* Une valeur par case : 1 = mur, 0 = passage. */
    int     *has_pellet;     /* Une valeur par case : 1 = pastille, 0 = aucune. */
    int     *has_power;      /* Une valeur par case : 1 = super-pastille, 0 = aucune. */
    uint16_t n_tiles;
    uint16_t pac_spawn;
    uint16_t ghost_spawn[MAX_GHOSTS];
    uint8_t  n_ghost_spawns;
} Maze;

/* Charge une carte rectangulaire ('#' mur, '.' pastille, 'O' super-pastille,
 * ' ' passage vide, 'p' départ de Pac-Man, 'g' départ d'un fantôme).
 * La structure doit être initialisée à zéro. Renvoie 1 en cas de succès,
 * 0 en cas d'échec. Alloue les tableaux de cases; appeler maze_free() pour
 * les libérer. */
int  maze_load_from_file(Maze *maze, const char *path);
void maze_free(Maze *maze);

/* Remplit out_moves avec jusqu'à 4 directions légales pour `agent` à sa
 * position actuelle dans `st` (agent 0 = Pac-Man, 1..n_ghosts = fantômes).
 * Pac-Man peut faire demi-tour librement; les fantômes ne le peuvent qu'en
 * impasse. Renvoie le nombre de directions écrites. */
int legal_moves(const Maze *maze, const State *st, int agent, Direction out_moves[4]);
/* Variante pour l'IA : autorise un fantôme à faire demi-tour si cela réduit
 * la distance de plus court chemin jusqu'à Pac-Man. */
int legal_moves_with_distances(const Maze *maze, const State *st, int agent,
                               const DistanceMatrix *dm,
                               Direction out_moves[4]);

/* Applique `dir` si elle est légale. Un fantôme ne peut pas entrer sur la case
 * d'un autre; en cas de collision frontale, le fantôme d'indice inférieur est
 * prioritaire et celui d'indice supérieur fait demi-tour. Met aussi à jour
 * les objets collectés par Pac-Man, le score et l'effroi des fantômes. */
void apply_move(const Maze *maze, State *st, int agent, Direction dir);
/* Applique un déplacement renvoyé par legal_moves_with_distances(). */
void apply_move_with_distances(const Maze *maze, State *st, int agent,
                               Direction dir, const DistanceMatrix *dm);

/* Convertit un indice de case en coordonnées (x, y), et inversement.
 * Utilisé par bfs.c et eval.c. */
uint16_t tile_index(const Maze *maze, uint8_t x, uint8_t y);
void     tile_xy(const Maze *maze, uint16_t tile, uint8_t *x, uint8_t *y);

#endif /* Fin de garde MAZE_H. */
