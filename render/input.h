#ifndef INPUT_H
#define INPUT_H

#include "../core/state.h"

/* Récupère les événements SDL en attente. Écrit dans *out_dir la direction
 * indiquée par la dernière flèche pressée, dans *key_pressed si une touche a
 * été pressée, et renvoie 1 si l'utilisateur a demandé à quitter. */
int poll_input(Direction *out_dir, int *key_pressed);

#endif /* Fin de garde INPUT_H. */
