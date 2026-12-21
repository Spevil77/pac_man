#ifndef INPUT_H
#define INPUT_H

#include "../core/state.h"

/* Polls pending SDL events. Sets *out_dir to the newly pressed arrow direction,
 * or DIR_NONE if no new arrow key was pressed. Returns 1 if the user requested
 * quit (SDL_QUIT or Escape), otherwise 0. */
int poll_input(Direction *out_dir);

#endif /* INPUT_H */
