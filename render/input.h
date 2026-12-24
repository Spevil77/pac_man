#ifndef INPUT_H
#define INPUT_H

#include "../core/state.h"

/* Polls pending SDL events. Sets *out_dir to the newly pressed arrow direction,
 * *key_pressed if any key was pressed, and returns 1 if the user requested quit. */
int poll_input(Direction *out_dir, int *key_pressed);

#endif /* INPUT_H */
