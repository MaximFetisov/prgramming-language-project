#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stddef.h>
#include "map.h"

#define READY_TIME  2.0f
#define FRIGHT_TIME 6.0f
#define START_LIVES 3
#define INVULNERABLE_TIME 1.5f

typedef enum {
    GS_MENU,
    GS_READY,
    GS_PLAYING,
    GS_PAUSED,
    GS_LEVEL_CLEAR,
    GS_GAME_OVER
} GameState;

typedef enum {
    GST_CHASE,
    GST_FRIGHTENED,
    GST_EATEN
} GhostState;

typedef enum {
    GH_BLINKY,
    GH_PINKY,
    GH_INKY,
    GH_CLYDE
} GhostId;

typedef struct {
    Point tile;
    Dir dir;
    float prog;
} Mover;

typedef struct {
    Mover m;
    Dir desired;
    Dir facing;
} Player;

typedef struct {
    GhostId id;
    GhostState state;
    Mover m;
    bool allow_reverse;
} Ghost;

typedef struct {
    Dir dir;
    bool confirm, pause, back;
} GameInput;

typedef struct Game {
    GameState state;
    float state_timer;
    Map map, map_initial;
    Player player;
    Ghost ghosts[GHOST_COUNT];
    int score;
    int lives;
    float fright_timer;
    float invulnerable_timer;
    bool quit;
} Game;

bool game_init(Game *g, const char *level_path,
               char *err, size_t err_size);
void game_input(Game *g, const GameInput *in);
void game_update(Game *g, float dt);

void mover_pos(const Mover *m, float *x, float *y);
Point ghost_target(const Game *g, const Ghost *gh);

#endif
