#include "game.h"
#include "pathfind.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PLAYER_SPEED 7.5f
#define GHOST_SPEED 6.5f
#define FRIGHT_SPEED 4.0f
#define EATEN_SPEED 12.0f
#define COLLISION_DIST 0.55f

#define DOT_SCORE 10
#define POWER_SCORE 50
#define GHOST_SCORE 200

static void add_score(Game *g, int n)
{
    g->score += n;
}

static void enter_state(Game *g, GameState s)
{
    g->state = s;
    g->state_timer = 0.f;
}

void mover_pos(const Mover *m, float *x, float *y)
{
    *x = (float)m->tile.x + (float)dir_dx(m->dir) * m->prog;
    *y = (float)m->tile.y + (float)dir_dy(m->dir) * m->prog;
}

typedef void (*EntityFn)(Game *, void *);

static void mover_advance(Game *g, Mover *m, float dist,
                          void *ent, EntityFn choose,
                          EntityFn arrive)
{
    for (int guard = 0; dist > 0.f && guard < 8; guard++) {
        if (m->dir == DIR_NONE) {
            choose(g, ent);
            if (m->dir == DIR_NONE)
                return;
        }

        float rem = 1.f - m->prog;

        if (dist < rem) {
            m->prog += dist;
            return;
        }

        dist -= rem;
        m->tile = map_neighbor(&g->map, m->tile, m->dir);
        m->prog = 0.f;

        if (arrive)
            arrive(g, ent);

        choose(g, ent);
    }
}

static void start_fright(Game *g)
{
    g->fright_timer = FRIGHT_TIME;

    for (int i = 0; i < GHOST_COUNT; i++) {
        Ghost *gh = &g->ghosts[i];

        if (gh->state == GST_CHASE) {
            gh->state = GST_FRIGHTENED;
            gh->allow_reverse = true;
        }
    }
}

static void player_choose(Game *g, void *ent)
{
    Player *p = ent;
    Mover *m = &p->m;

    Point want = map_neighbor(&g->map, m->tile, p->desired);

    if (p->desired != DIR_NONE &&
        map_walkable(&g->map, want)) {
        m->dir = p->desired;
        p->facing = p->desired;
    }
    else if (m->dir != DIR_NONE &&
             map_walkable(&g->map,
                 map_neighbor(&g->map, m->tile, m->dir))) {
        /* Continue in the current direction. */
    }
    else {
        m->dir = DIR_NONE;
    }
}

static void player_arrive(Game *g, void *ent)
{
    Player *p = ent;
    Tile *t = &g->map.tiles[p->m.tile.y][p->m.tile.x];

    if (*t == TILE_DOT) {
        *t = TILE_EMPTY;
        g->map.dots_left--;
        add_score(g, DOT_SCORE);
    }
    else if (*t == TILE_POWER) {
        *t = TILE_EMPTY;
        g->map.dots_left--;
        add_score(g, POWER_SCORE);
        start_fright(g);
    }
}

static void player_update(Game *g, float dt)
{
    Player *p = &g->player;

    if (p->m.dir != DIR_NONE &&
        p->desired == dir_opposite(p->m.dir) &&
        p->m.prog > 0.f) {
        p->m.tile = map_neighbor(&g->map, p->m.tile, p->m.dir);
        p->m.prog = 1.f - p->m.prog;
        p->m.dir = p->desired;
        p->facing = p->desired;
    }

    mover_advance(g, &p->m, PLAYER_SPEED * dt,
                  p, player_choose, player_arrive);
}

static Point chase_target(const Game *g, const Ghost *gh)
{
    Point p = g->player.m.tile;
    Dir f = g->player.facing;

    switch (gh->id) {
    case GH_BLINKY:
        return p;

    case GH_PINKY:
        return (Point){
            p.x + 4 * dir_dx(f),
            p.y + 4 * dir_dy(f)
        };

    case GH_INKY: {
        Point pivot = {
            p.x + 2 * dir_dx(f),
            p.y + 2 * dir_dy(f)
        };
        Point b = g->ghosts[GH_BLINKY].m.tile;

        return (Point){
            2 * pivot.x - b.x,
            2 * pivot.y - b.y
        };
    }

    case GH_CLYDE: {
        int dx = gh->m.tile.x - p.x;
        int dy = gh->m.tile.y - p.y;

        return (dx * dx + dy * dy > 64)
            ? p : g->map.ghost_start[GH_CLYDE];
    }

    default:
        return p;
    }
}

Point ghost_target(const Game *g, const Ghost *gh)
{
    Point t;

    if (gh->state == GST_EATEN)
        t = g->map.ghost_start[gh->id];
    else
        t = chase_target(g, gh);

    return map_nearest_walkable(&g->map, t);
}

static Dir random_dir(Point at, const Map *m, Dir forbid)
{
    Dir candidates[4];
    int n = 0;

    for (int d = 0; d < 4; d++) {
        if ((Dir)d == forbid)
            continue;

        if (map_walkable(m, map_neighbor(m, at, (Dir)d)))
            candidates[n++] = (Dir)d;
    }

    if (n == 0) {
        if (forbid != DIR_NONE &&
            map_walkable(m, map_neighbor(m, at, forbid)))
            return forbid;

        return DIR_NONE;
    }

    return candidates[rand() % n];
}

static void ghost_choose(Game *g, void *ent)
{
    Ghost *gh = ent;
    Point t = gh->m.tile;

    if (gh->state == GST_EATEN &&
        point_eq(t, g->map.ghost_start[gh->id])) {
        gh->state = GST_CHASE;
    }

    Dir forbid = gh->allow_reverse
        ? DIR_NONE : dir_opposite(gh->m.dir);
    gh->allow_reverse = false;

    Dir d = DIR_NONE;

    if (gh->state == GST_FRIGHTENED) {
        d = random_dir(t, &g->map, forbid);
    }
    else {
        Point target = ghost_target(g, gh);

        if (!bfs_next_dir(&g->map, t, target, forbid, &d) &&
            !bfs_next_dir(&g->map, t, target, DIR_NONE, &d)) {
            d = random_dir(t, &g->map, forbid);
        }
    }

    gh->m.dir = d;
}

static float ghost_speed(const Ghost *gh)
{
    switch (gh->state) {
    case GST_FRIGHTENED:
        return FRIGHT_SPEED;
    case GST_EATEN:
        return EATEN_SPEED;
    default:
        return GHOST_SPEED;
    }
}

static void ghosts_update(Game *g, float dt)
{
    for (int i = 0; i < GHOST_COUNT; i++) {
        Ghost *gh = &g->ghosts[i];

        mover_advance(g, &gh->m, ghost_speed(gh) * dt,
                      gh, ghost_choose, NULL);
    }
}

static void reset_entities(Game *g)
{
    g->player.m.tile = g->map.player_start;
    g->player.m.dir = DIR_NONE;
    g->player.m.prog = 0.f;
    g->player.desired = DIR_NONE;
    g->player.facing = DIR_LEFT;

    for (int i = 0; i < GHOST_COUNT; i++) {
        Ghost *gh = &g->ghosts[i];

        gh->id = (GhostId)i;
        gh->state = GST_CHASE;
        gh->m.tile = g->map.ghost_start[i];
        gh->m.dir = DIR_NONE;
        gh->m.prog = 0.f;
        gh->allow_reverse = false;
    }

    g->fright_timer = 0.f;
}

/* Lose one life, then either respawn or finish the game. */
static void lose_life(Game *g)
{
    if (g->lives > 0)
        g->lives--;

    if (g->lives <= 0) {
        g->lives = 0;
        g->invulnerable_timer = 0.f;
        enter_state(g, GS_GAME_OVER);
        return;
    }

    reset_entities(g);
    g->invulnerable_timer = INVULNERABLE_TIME;
    enter_state(g, GS_READY);
}

static void check_collisions(Game *g)
{
    if (g->invulnerable_timer > 0.f)
        return;

    float px, py;
    mover_pos(&g->player.m, &px, &py);

    for (int i = 0; i < GHOST_COUNT; i++) {
        Ghost *gh = &g->ghosts[i];

        if (gh->state == GST_EATEN)
            continue;

        float gx, gy;
        mover_pos(&gh->m, &gx, &gy);

        float dx = px - gx;
        float dy = py - gy;

        if (dx * dx + dy * dy >
            COLLISION_DIST * COLLISION_DIST)
            continue;

        if (gh->state == GST_FRIGHTENED) {
            gh->state = GST_EATEN;
            gh->allow_reverse = true;
            add_score(g, GHOST_SCORE);
        }
        else {
            lose_life(g);
            return;
        }
    }
}

static void start_round(Game *g)
{
    g->map = g->map_initial;
    reset_entities(g);
    g->invulnerable_timer = 0.f;
    enter_state(g, GS_READY);
}

bool game_init(Game *g, const char *level_path,
               char *err, size_t err_size)
{
    memset(g, 0, sizeof *g);
    srand((unsigned)time(NULL));

    if (!level_path)
        level_path = "assets/levels/level1.txt";

    if (!map_load_file(&g->map, level_path, err, err_size))
        return false;

    g->map_initial = g->map;
    g->score = 0;
    g->lives = START_LIVES;

    start_round(g);
    enter_state(g, GS_MENU);

    return true;
}

void game_input(Game *g, const GameInput *in)
{
    switch (g->state) {
    case GS_MENU:
        if (in->confirm) {
            g->score = 0;
            g->lives = START_LIVES;
            g->invulnerable_timer = 0.f;
            start_round(g);
        }
        if (in->back)
            g->quit = true;
        break;

    case GS_READY:
        break;

    case GS_PLAYING:
        if (in->dir != DIR_NONE)
            g->player.desired = in->dir;

        if (in->pause || in->back)
            enter_state(g, GS_PAUSED);
        break;

    case GS_PAUSED:
        if (in->pause || in->confirm)
            enter_state(g, GS_PLAYING);

        if (in->back)
            enter_state(g, GS_MENU);
        break;

    case GS_LEVEL_CLEAR:
    case GS_GAME_OVER:
        if (in->confirm || in->back)
            enter_state(g, GS_MENU);
        break;
    }
}

void game_update(Game *g, float dt)
{
    if (dt > 0.05f)
        dt = 0.05f;
    if (dt < 0.f)
        dt = 0.f;

    g->state_timer += dt;

    switch (g->state) {
    case GS_MENU:
    case GS_PAUSED:
    case GS_GAME_OVER:
        return;

    case GS_READY:
        if (g->invulnerable_timer > 0.f) {
            g->invulnerable_timer -= dt;
            if (g->invulnerable_timer < 0.f)
                g->invulnerable_timer = 0.f;
        }

        if (g->state_timer >= READY_TIME)
            enter_state(g, GS_PLAYING);
        return;

    case GS_LEVEL_CLEAR:
        if (g->state_timer >= 2.0f)
            enter_state(g, GS_MENU);
        return;

    case GS_PLAYING:
        break;
    }

    if (g->invulnerable_timer > 0.f) {
        g->invulnerable_timer -= dt;
        if (g->invulnerable_timer < 0.f)
            g->invulnerable_timer = 0.f;
    }

    if (g->fright_timer > 0.f) {
        g->fright_timer -= dt;

        if (g->fright_timer <= 0.f) {
            g->fright_timer = 0.f;

            for (int i = 0; i < GHOST_COUNT; i++) {
                if (g->ghosts[i].state == GST_FRIGHTENED)
                    g->ghosts[i].state = GST_CHASE;
            }
        }
    }

    player_update(g, dt);
    ghosts_update(g, dt);
    check_collisions(g);

    if (g->state == GS_PLAYING && g->map.dots_left <= 0)
        enter_state(g, GS_LEVEL_CLEAR);
}
