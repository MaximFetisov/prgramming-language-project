#include "render.h"
#include "font.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define TILE       24
#define HUD_TOP    28
#define HUD_BOTTOM 8

#define PACMAN_MOUTH_MAX  0.65f
#define PACMAN_ANIM_SPEED 7.0f

static const SDL_Color C_BLACK  = { 0, 0, 0, 255 };
static const SDL_Color C_WHITE  = { 255, 255, 255, 255 };
static const SDL_Color C_YELLOW = { 255, 230, 0, 255 };
static const SDL_Color C_WALL   = { 33, 33, 222, 255 };
static const SDL_Color C_DOT    = { 255, 184, 174, 255 };
static const SDL_Color C_FRIGHT = { 33, 33, 222, 255 };

static const SDL_Color GHOST_COLORS[GHOST_COUNT] = {
    { 255, 0, 0, 255 },
    { 255, 184, 255, 255 },
    { 0, 255, 255, 255 },
    { 255, 184, 82, 255 }
};

static void set_color(SDL_Renderer *r, SDL_Color c)
{
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

static void fill_rect(SDL_Renderer *r, int x, int y, int w, int h)
{
    SDL_Rect rc = { x, y, w, h };
    SDL_RenderFillRect(r, &rc);
}

static void fill_circle(SDL_Renderer *r, int cx, int cy, int rad)
{
    for (int dy = -rad; dy <= rad; dy++) {
        int w = (int)sqrtf((float)(rad * rad - dy * dy));
        fill_rect(r, cx - w, cy + dy, 2 * w + 1, 1);
    }
}

static int text_width(const char *s, int scale)
{
    return (int)strlen(s) * (GLYPH_W + 1) * scale - scale;
}

static void draw_text(SDL_Renderer *r, int x, int y, int scale,
                      const char *s, SDL_Color c)
{
    set_color(r, c);

    for (; *s; s++, x += (GLYPH_W + 1) * scale) {
        const unsigned char *gl = font_glyph(*s);
        if (!gl)
            continue;

        for (int row = 0; row < GLYPH_H; row++) {
            for (int col = 0; col < GLYPH_W; col++) {
                if (gl[row] & (1 << (GLYPH_W - 1 - col))) {
                    fill_rect(r,
                        x + col * scale,
                        y + row * scale,
                        scale, scale);
                }
            }
        }
    }
}

static void draw_text_center(SDL_Renderer *r, int cx, int y, int scale,
                             const char *s, SDL_Color c)
{
    draw_text(r, cx - text_width(s, scale) / 2, y, scale, s, c);
}

static void overlay(SDL_Renderer *r, int w, int h, Uint8 alpha)
{
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, alpha);
    fill_rect(r, 0, 0, w, h);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
}

static bool is_wall(const Map *m, int x, int y)
{
    if (x < 0 || x >= m->w || y < 0 || y >= m->h)
        return true;

    return m->tiles[y][x] == TILE_WALL;
}

static void draw_maze(SDL_Renderer *r, const Game *g,
                      int ox, int oy, double t)
{
    const Map *m = &g->map;

    for (int y = 0; y < m->h; y++) {
        for (int x = 0; x < m->w; x++) {
            int px = ox + x * TILE;
            int py = oy + y * TILE;

            switch (m->tiles[y][x]) {
            case TILE_WALL:
                set_color(r, C_WALL);

                if (!is_wall(m, x, y - 1))
                    fill_rect(r, px, py, TILE, 3);
                if (!is_wall(m, x, y + 1))
                    fill_rect(r, px, py + TILE - 3, TILE, 3);
                if (!is_wall(m, x - 1, y))
                    fill_rect(r, px, py, 3, TILE);
                if (!is_wall(m, x + 1, y))
                    fill_rect(r, px + TILE - 3, py, 3, TILE);
                break;

            case TILE_DOT:
                set_color(r, C_DOT);
                fill_circle(r, px + TILE / 2, py + TILE / 2, 2);
                break;

            case TILE_POWER:
                if (((int)(t * 3.0)) & 1) {
                    set_color(r, C_DOT);
                    fill_circle(r, px + TILE / 2, py + TILE / 2, 6);
                }
                break;

            default:
                break;
            }
        }
    }
}

static float pacman_mouth_angle(double t, bool moving)
{
    if (!moving)
        return 0.05f;

    float phase = (float)(t * PACMAN_ANIM_SPEED);
    float openness = (1.0f - cosf(phase)) * 0.5f;

    return openness * PACMAN_MOUTH_MAX;
}

static void draw_pacman(SDL_Renderer *r, int cx, int cy,
                        int rad, Dir facing, float half)
{
    float fx = (float)dir_dx(facing);
    float fy = (float)dir_dy(facing);
    float cos_half = cosf(half);

    set_color(r, C_YELLOW);

    for (int dy = -rad; dy <= rad; dy++) {
        for (int dx = -rad; dx <= rad; dx++) {
            int d2 = dx * dx + dy * dy;

            if (d2 > rad * rad)
                continue;

            if (d2 > 0 &&
                ((float)dx * fx + (float)dy * fy) /
                sqrtf((float)d2) > cos_half)
                continue;

            SDL_RenderDrawPoint(r, cx + dx, cy + dy);
        }
    }
}

static void draw_life_icon(SDL_Renderer *r, int cx, int cy)
{
    draw_pacman(r, cx, cy, 6, DIR_RIGHT, 0.25f);
}

static void draw_ghost(SDL_Renderer *r, const Ghost *gh,
                       int cx, int cy)
{
    bool fright = gh->state == GST_FRIGHTENED;
    Dir look = gh->m.dir == DIR_NONE ? DIR_LEFT : gh->m.dir;

    int lx = dir_dx(look);
    int ly = dir_dy(look);
    int rad = 10;

    if (gh->state != GST_EATEN) {
        set_color(r, fright ? C_FRIGHT : GHOST_COLORS[gh->id]);

        fill_circle(r, cx, cy - 1, rad);
        fill_rect(r, cx - rad, cy - 1, 2 * rad + 1, rad + 2);

        for (int i = -rad; i <= rad; i += 4)
            fill_rect(r, cx + i, cy + rad - 1, 3, 3);
    }

    set_color(r, C_WHITE);
    fill_circle(r, cx - 4 + lx, cy - 3 + ly, 3);
    fill_circle(r, cx + 4 + lx, cy - 3 + ly, 3);

    set_color(r, C_BLACK);
    fill_circle(r, cx - 4 + lx * 2, cy - 3 + ly * 2, 1);
    fill_circle(r, cx + 4 + lx * 2, cy - 3 + ly * 2, 1);
}

void render_logical_size(const Game *g, int *w, int *h)
{
    *w = g->map.w * TILE;
    *h = g->map.h * TILE + HUD_TOP + HUD_BOTTOM;
}

void render_game(SDL_Renderer *r, const Game *g, double t)
{
    int lw, lh;
    render_logical_size(g, &lw, &lh);

    int ox = 0;
    int oy = HUD_TOP;

    set_color(r, C_BLACK);
    SDL_RenderClear(r);

    draw_maze(r, g, ox, oy, t);

    /* Ghosts */
    for (int i = 0; i < GHOST_COUNT; i++) {
        const Ghost *gh = &g->ghosts[i];

        float gx, gy;
        mover_pos(&gh->m, &gx, &gy);

        int cx = ox + (int)(gx * TILE + TILE / 2);
        int cy = oy + (int)(gy * TILE + TILE / 2);

        draw_ghost(r, gh, cx, cy);
    }

    /* Player */
    if (g->state != GS_GAME_OVER) {
        float px, py;
        mover_pos(&g->player.m, &px, &py);

        int cx = ox + (int)(px * TILE + TILE / 2);
        int cy = oy + (int)(py * TILE + TILE / 2);

        bool moving = g->player.m.dir != DIR_NONE;
        float mouth = pacman_mouth_angle(t, moving);

        draw_pacman(r, cx, cy, 10, g->player.facing, mouth);
    }

    /* HUD */
    char buf[32];
    snprintf(buf, sizeof buf, "SCORE %d", g->score);
    draw_text(r, 8, 6, 2, buf, C_WHITE);

    /* Remaining lives */
    for (int i = 0; i < g->lives; i++) {
        int x = lw - 14 - i * 18;
        draw_life_icon(r, x, HUD_TOP / 2);
    }

    /* Game states */
    if (g->state == GS_MENU) {
        overlay(r, lw, lh, 160);
        draw_text_center(r, lw / 2, lh / 2 - 30,
                         3, "PACMAN", C_YELLOW);
        draw_text_center(r, lw / 2, lh / 2 + 10,
                         2, "PRESS ENTER", C_WHITE);
    }
    else if (g->state == GS_READY) {
        draw_text_center(r, lw / 2, lh / 2 - 8,
                         2, "READY!", C_YELLOW);
    }
    else if (g->state == GS_PAUSED) {
        overlay(r, lw, lh, 140);
        draw_text_center(r, lw / 2, lh / 2 - 8,
                         2, "PAUSED", C_WHITE);
    }
    else if (g->state == GS_LEVEL_CLEAR) {
        overlay(r, lw, lh, 140);
        draw_text_center(r, lw / 2, lh / 2 - 8,
                         2, "YOU WIN!", C_YELLOW);
    }
    else if (g->state == GS_GAME_OVER) {
        overlay(r, lw, lh, 160);
        draw_text_center(r, lw / 2, lh / 2 - 8,
                         2, "GAME OVER", C_WHITE);
    }

    SDL_RenderPresent(r);
}
