#ifndef STATE_H
#define STATE_H

#include <stdint.h>

#define MAX_GHOSTS 4
#define MAX_MAZE_TILES 1024

typedef enum
{
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

/* Convention d'index des agents, utilisée dans minimax.c et eval.c :
 *   agent == 0        -> Pac-Man (nœud max)
 *   agent entre 1 et N_GHOSTS -> fantômes, dans l'ordre fixe (nœuds min)
 * Un pli se termine lorsque l'indice des fantômes revient à 0. */
typedef struct
{
    uint16_t pac_pos; /* Indice de case dans le tableau linéaire du labyrinthe. */
    uint8_t pac_dir;  /* Dernière direction prise, pour la règle sans demi-tour. */
    uint8_t pac_dead;

    uint16_t ghost_pos[MAX_GHOSTS];
    uint8_t ghost_dir[MAX_GHOSTS];
    uint8_t ghost_scared[MAX_GHOSTS]; /* Durée d'effroi restante; 0 = non effrayé. */
    uint8_t ghost_wait_ticks[MAX_GHOSTS]; /* Ticks restants avant le déplacement. */

    int pellets[MAX_MAZE_TILES]; /* 1 = pastille ordinaire présente, 0 = case vide. */
    uint16_t pellets_remaining;  /* Nombre de pastilles ordinaires et spéciales restantes. */
    int16_t score;
    uint8_t lives;                          /* Vies restantes. */
    uint16_t power_pellets[MAX_MAZE_TILES]; /* 1 = super-pastille présente, 0 = case vide. */
    uint8_t n_ghosts;                       /* Nombre de fantômes actifs dans ghost_pos[] (<= MAX_GHOSTS). */
} State;

/* State est passé et copié par valeur pendant la recherche. Son tableau de
 * pastilles contient une entrée par case prise en charge et conserve donc
 * toute la disposition des pastilles lors d'une copie. */

#endif /* Fin de garde STATE_H. */
