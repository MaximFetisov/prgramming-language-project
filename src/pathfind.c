#include "pathfind.h"

#include <string.h>

int bfs_path(const Map *m, Point from, Point to, Dir forbid,
             Point *out, int max_out)
{
    if (from.x < 0 || from.x >= m->w || from.y < 0 || from.y >= m->h) return -1;
    if (point_eq(from, to)) return 0;
    if (!map_walkable(m, to)) return -1;

    int   dist[MAP_MAX_H][MAP_MAX_W];
    Point parent[MAP_MAX_H][MAP_MAX_W];
    Point queue[MAP_MAX_H * MAP_MAX_W];
    memset(dist, -1, sizeof dist);

    int head = 0, tail = 0;
    dist[from.y][from.x] = 0;
    queue[tail++] = from;
    bool found = false;

    while (head < tail && !found) {
        Point cur = queue[head++];
        bool is_start = point_eq(cur, from);
        for (int d = 0; d < 4; d++) {
            if (is_start && (Dir)d == forbid) continue;
            Point n = map_neighbor(m, cur, (Dir)d);
            if (!map_walkable(m, n) || dist[n.y][n.x] >= 0) continue;
            dist[n.y][n.x]   = dist[cur.y][cur.x] + 1;
            parent[n.y][n.x] = cur;
            queue[tail++]    = n;
            if (point_eq(n, to)) { found = true; break; }
        }
    }
    if (!found) return -1;

    int len = dist[to.y][to.x];
    if (out && max_out > 0) {
        Point cur = to;
        for (int i = len - 1; i >= 0; i--) {
            if (i < max_out) out[i] = cur;
            cur = parent[cur.y][cur.x];
        }
    }
    return len;
}

int bfs_distance(const Map *m, Point from, Point to)
{
    return bfs_path(m, from, to, DIR_NONE, NULL, 0);
}

bool bfs_next_dir(const Map *m, Point from, Point to, Dir forbid, Dir *out)
{
    Point step;
    if (bfs_path(m, from, to, forbid, &step, 1) <= 0) return false;
    for (int d = 0; d < 4; d++) {
        if (point_eq(map_neighbor(m, from, (Dir)d), step)) {
            *out = (Dir)d;
            return true;
        }
    }
    return false;
}
