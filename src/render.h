#ifndef RENDER_H
#define RENDER_H

#include <SDL2/SDL.h>
#include "game.h"

void render_logical_size(const Game *g, int *w, int *h);
void render_game(SDL_Renderer *r, const Game *g, double t);

#endif
