#include "map.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Dir dir_opposite(Dir d)
{
    switch (d) {
    case DIR_UP:    return DIR_DOWN;
    case DIR_DOWN:  return DIR_UP;
    case DIR_LEFT:  return DIR_RIGHT;
    case DIR_RIGHT: return DIR_LEFT;
    default:        return DIR_NONE;
    }
}

int dir_dx(Dir d) { return d == DIR_LEFT ? -1 : d == DIR_RIGHT ? 1 : 0; }
int dir_dy(Dir d) { return d == DIR_UP   ? -1 : d == DIR_DOWN  ? 1 : 0; }

#define FAIL(...) do { if (err && err_size) snprintf(err, err_size, __VA_ARGS__); return false; } while (0)

bool map_load_text(Map *m, const char *text, char *err, size_t err_size)
{
    memset(m, 0, sizeof *m);
    int width = -1, row = 0;
    bool has_p = false;
    int ghosts = 0;
    /* ghost markers: B=0, Y=1, I=2, C=3 */
    bool has_g[GHOST_COUNT] = {0};

    const char *p = text;
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        size_t l = len;
        if (l && p[l - 1] == '\r') l--;
        const char *line = p;
        p += len + (eol ? 1 : 0);
        if (l == 0) continue;

        if (width < 0) {
            if (l > MAP_MAX_W) FAIL("map too wide: %zu > %d", l, MAP_MAX_W);
            width = (int)l;
        } else if ((int)l != width) {
            FAIL("row %d has width %zu, expected %d", row, l, width);
        }
        if (row >= MAP_MAX_H) FAIL("map too tall (max %d rows)", MAP_MAX_H);

        for (int x = 0; x < width; x++) {
            Tile t = TILE_EMPTY;
            Point here = { x, row };
            char ch = line[x];
            switch (ch) {
            case '#': t = TILE_WALL; break;
            case '.': t = TILE_DOT;   m->dots_total++; break;
            case 'o': t = TILE_POWER; m->dots_total++; break;
            case ' ': t = TILE_EMPTY; break;
            case 'P':
                if (has_p) FAIL("more than one 'P'");
                m->player_start = here; has_p = true; break;
            case 'B': case 'Y': case 'I': case 'C': {
                int id = (ch == 'B') ? 0 : (ch == 'Y') ? 1 : (ch == 'I') ? 2 : 3;
                if (has_g[id]) FAIL("duplicate ghost marker '%c'", ch);
                m->ghost_start[id] = here;
                has_g[id] = true;
                ghosts++;
                break;
            }
            default:
                FAIL("unknown tile '%c' at (%d,%d)", ch, x, row);
            }
            m->tiles[row][x] = t;
        }
        row++;
    }

    if (row < 3 || width < 3) FAIL("map too small");
    if (!has_p) FAIL("missing player start 'P'");
    if (ghosts != GHOST_COUNT) FAIL("need exactly %d ghost markers (B Y I C), found %d", GHOST_COUNT, ghosts);

    m->w = width;
    m->h = row;
    m->dots_left = m->dots_total;
    return true;
}

bool map_load_file(Map *m, const char *path, char *err, size_t err_size)
{
    FILE *f = fopen(path, "rb");
    if (!f) FAIL("cannot open '%s'", path);
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); FAIL("seek failed"); }
    long size = ftell(f);
    if (size <= 0 || size > 64 * 1024) { fclose(f); FAIL("bad file size %ld", size); }
    rewind(f);

    char *buf = malloc((size_t)size + 1);
    if (!buf) { fclose(f); FAIL("out of memory"); }
    size_t n = fread(buf, 1, (size_t)size, f);
    bool read_error = ferror(f) != 0;
    fclose(f);
    if (read_error || n != (size_t)size) {
        free(buf);
        FAIL("could not read the whole map file");
    }
    buf[n] = '\0';

    bool ok = map_load_text(m, buf, err, err_size);
    free(buf);
    return ok;
}

Tile map_tile(const Map *m, int x, int y)
{
    if (x < 0 || x >= m->w || y < 0 || y >= m->h) return TILE_WALL;
    return m->tiles[y][x];
}

bool map_walkable(const Map *m, Point p)
{
    return map_tile(m, p.x, p.y) != TILE_WALL;
}

Point map_neighbor(const Map *m, Point p, Dir d)
{
    (void)m;
    return (Point){ p.x + dir_dx(d), p.y + dir_dy(d) };
}

Point map_nearest_walkable(const Map *m, Point target)
{
    if (map_walkable(m, target)) return target;
    Point best = target;
    long best_d2 = -1;
    for (int y = 0; y < m->h; y++) {
        for (int x = 0; x < m->w; x++) {
            Point c = { x, y };
            if (!map_walkable(m, c)) continue;
            long dx = x - target.x, dy = y - target.y;
            long d2 = dx * dx + dy * dy;
            if (best_d2 < 0 || d2 < best_d2) { best_d2 = d2; best = c; }
        }
    }
    return best;
}
