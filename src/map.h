#ifndef MAP_H
#define MAP_H

#include <stdbool.h>
#include <stddef.h>

#define MAP_MAX_W 40
#define MAP_MAX_H 40
#define GHOST_COUNT 4

typedef struct { int x, y; } Point;

typedef enum { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT, DIR_NONE } Dir;

typedef enum {
    TILE_EMPTY,
    TILE_WALL,
    TILE_DOT,
    TILE_POWER
} Tile;

typedef struct {
    int w, h;
    Tile tiles[MAP_MAX_H][MAP_MAX_W];
    int dots_left, dots_total;
    Point player_start;
    Point ghost_start[GHOST_COUNT];  /* B, Y, I, C */
} Map;

Dir  dir_opposite(Dir d);
int  dir_dx(Dir d);
int  dir_dy(Dir d);
static inline bool point_eq(Point a, Point b) { return a.x == b.x && a.y == b.y; }

bool map_load_text(Map *m, const char *text, char *err, size_t err_size);
bool map_load_file(Map *m, const char *path, char *err, size_t err_size);

Tile  map_tile(const Map *m, int x, int y);         
bool  map_walkable(const Map *m, Point p);
Point map_neighbor(const Map *m, Point p, Dir d);    
Point map_nearest_walkable(const Map *m, Point target);

#endif
