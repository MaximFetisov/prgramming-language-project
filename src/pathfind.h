#ifndef PATHFIND_H
#define PATHFIND_H

#include "map.h"

int  bfs_path(const Map *m, Point from, Point to, Dir forbid,
              Point *out, int max_out);

int  bfs_distance(const Map *m, Point from, Point to);

bool bfs_next_dir(const Map *m, Point from, Point to, Dir forbid, Dir *out);

#endif
