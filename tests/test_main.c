#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "pathfind.h"

#define LEVEL "assets/levels/level1.txt"

static int g_checks, g_fail;

#define CHECK(c)                                                   \
    do {                                                           \
        g_checks++;                                                \
        if (!(c)) {                                                \
            g_fail++;                                              \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);  \
        }                                                          \
    } while (0)

static Game G;

static void press(Dir d, bool confirm, bool pause, bool back)
{
    GameInput in = {d, confirm, pause, back};
    game_input(&G, &in);
}

static void run(float seconds)
{
    for (float t = 0; t < seconds; t += 1.f / 60.f)
        game_update(&G, 1.f / 60.f);
}

static void new_playing(void)
{
    char err[128];

    CHECK(game_init(&G, LEVEL, err, sizeof err));
    press(DIR_NONE, true, false, false);
    run(READY_TIME + 0.1f);

    CHECK(G.state == GS_PLAYING);
    CHECK(G.lives == START_LIVES);
}

static void place(Ghost *gh, Point t, GhostState s)
{
    gh->m.tile = t;
    gh->m.dir = DIR_NONE;
    gh->m.prog = 0.f;
    gh->state = s;
}

static void cause_collision(void)
{
    place(&G.ghosts[GH_BLINKY], G.player.m.tile, GST_CHASE);
    game_update(&G, 1.f / 60.f);
}

static void test_map(void)
{
    puts("map");

    Map m;
    char err[128];

    CHECK(map_load_file(&m, LEVEL, err, sizeof err));
    CHECK(m.w == 19 && m.h == 21);
    CHECK(m.dots_total == 206 && m.dots_left == m.dots_total);
    CHECK(map_walkable(&m, m.player_start));

    for (int i = 0; i < GHOST_COUNT; i++)
        CHECK(map_walkable(&m, m.ghost_start[i]));

    CHECK(map_tile(&m, -1, 3) == TILE_WALL);
    CHECK(map_tile(&m, 3, 99) == TILE_WALL);

    int unreachable = 0;

    for (int y = 0; y < m.h; y++) {
        for (int x = 0; x < m.w; x++) {
            if (m.tiles[y][x] == TILE_DOT ||
                m.tiles[y][x] == TILE_POWER) {
                if (bfs_distance(&m, m.player_start,
                                 (Point){x, y}) < 0)
                    unreachable++;
            }
        }
    }

    CHECK(unreachable == 0);

    Point nw = map_nearest_walkable(&m, (Point){0, 0});
    CHECK(map_walkable(&m, nw));
}

static void test_map_errors(void)
{
    puts("map errors");

    Map m;
    char err[128];

    CHECK(!map_load_text(&m, "###\n##\n###\n", err, sizeof err));
    CHECK(!map_load_text(&m, "###\n#P#\n###\n", err, sizeof err));
    CHECK(!map_load_text(&m, "#x#\n#P#\n###\n", err, sizeof err));
    CHECK(!map_load_text(&m, "#PP#\n#BY#\n#IC#\n", err, sizeof err));
    CHECK(!map_load_file(&m, "assets/levels/no_such_file.txt",
                         err, sizeof err));
    CHECK(map_load_text(&m, "#####\n#PBY#\n#IC.#\n#####\n",
                        err, sizeof err));
}

static void test_bfs(void)
{
    puts("bfs");

    Map m;
    char err[128];

    CHECK(map_load_file(&m, LEVEL, err, sizeof err));
    CHECK(bfs_distance(&m, (Point){1, 1}, (Point){17, 1}) == 20);
    CHECK(bfs_distance(&m, (Point){3, 3}, (Point){3, 3}) == 0);
    CHECK(bfs_distance(&m, (Point){3, 3}, (Point){0, 0}) == -1);

    Point path[64];

    int n = bfs_path(&m, (Point){1, 1}, (Point){17, 1},
                     DIR_NONE, path, 64);

    CHECK(n == 20);
    CHECK(point_eq(path[n - 1], (Point){17, 1}));

    Point prev = {1, 1};

    for (int i = 0; i < n; i++) {
        CHECK(abs(path[i].x - prev.x) +
              abs(path[i].y - prev.y) == 1);
        CHECK(map_walkable(&m, path[i]));
        prev = path[i];
    }

    Dir d = DIR_NONE;

    CHECK(bfs_next_dir(&m, (Point){5, 3}, (Point){1, 3},
                       DIR_NONE, &d) && d == DIR_LEFT);

    if (bfs_next_dir(&m, (Point){5, 3}, (Point){1, 3},
                     DIR_LEFT, &d))
        CHECK(d != DIR_LEFT);
}

static void test_strategies(void)
{
    puts("ghost strategies");

    new_playing();

    G.player.m.tile = (Point){9, 13};
    G.player.facing = DIR_UP;

    for (int i = 0; i < GHOST_COUNT; i++)
        G.ghosts[i].state = GST_CHASE;

    place(&G.ghosts[GH_BLINKY], (Point){9, 5}, GST_CHASE);
    place(&G.ghosts[GH_PINKY], (Point){1, 1}, GST_CHASE);
    place(&G.ghosts[GH_INKY], (Point){9, 5}, GST_CHASE);
    place(&G.ghosts[GH_CLYDE], (Point){1, 19}, GST_CHASE);

    CHECK(point_eq(ghost_target(&G, &G.ghosts[GH_BLINKY]),
                   (Point){9, 13}));
    CHECK(point_eq(ghost_target(&G, &G.ghosts[GH_PINKY]),
                   (Point){9, 9}));

    Point t = ghost_target(&G, &G.ghosts[GH_INKY]);
    CHECK(map_walkable(&G.map, t));
    CHECK(point_eq(t, (Point){9, 17}));

    CHECK(point_eq(ghost_target(&G, &G.ghosts[GH_CLYDE]),
                   (Point){9, 13}));

    G.ghosts[GH_CLYDE].m.tile = (Point){8, 13};

    CHECK(point_eq(ghost_target(&G, &G.ghosts[GH_CLYDE]),
                   G.map.ghost_start[GH_CLYDE]));
}

static void test_lives(void)
{
    puts("lives");

    new_playing();
    CHECK(G.lives == 3);

    int old_score = G.score;
    int old_dots = G.map.dots_left;

    cause_collision();

    CHECK(G.lives == 2);
    CHECK(G.state == GS_READY);
    CHECK(point_eq(G.player.m.tile, G.map.player_start));
    CHECK(G.score == old_score);
    CHECK(G.map.dots_left == old_dots);

    run(READY_TIME + 0.1f);
    CHECK(G.state == GS_PLAYING);

    cause_collision();

    CHECK(G.lives == 1);
    CHECK(G.state == GS_READY);

    run(READY_TIME + 0.1f);
    CHECK(G.state == GS_PLAYING);

    cause_collision();

    CHECK(G.lives == 0);
    CHECK(G.state == GS_GAME_OVER);

    press(DIR_NONE, true, false, false);
    CHECK(G.state == GS_MENU);

    press(DIR_NONE, true, false, false);

    CHECK(G.state == GS_READY);
    CHECK(G.lives == START_LIVES);
    CHECK(G.score == 0);
    CHECK(G.map.dots_left == G.map.dots_total);
}

static void test_game_fsm(void)
{
    puts("game fsm");

    char err[128];

    CHECK(game_init(&G, LEVEL, err, sizeof err));
    CHECK(G.state == GS_MENU);
    CHECK(G.lives == START_LIVES);

    press(DIR_NONE, true, false, false);
    CHECK(G.state == GS_READY);

    run(READY_TIME + 0.1f);
    CHECK(G.state == GS_PLAYING);

    Point tile = G.ghosts[GH_BLINKY].m.tile;
    float prog = G.ghosts[GH_BLINKY].m.prog;

    press(DIR_NONE, false, true, false);
    CHECK(G.state == GS_PAUSED);

    run(3.f);

    CHECK(point_eq(G.ghosts[GH_BLINKY].m.tile, tile));
    CHECK(G.ghosts[GH_BLINKY].m.prog == prog);

    press(DIR_NONE, false, true, false);
    CHECK(G.state == GS_PLAYING);

    press(DIR_NONE, false, false, true);
    CHECK(G.state == GS_PAUSED);

    press(DIR_NONE, false, false, true);
    CHECK(G.state == GS_MENU);

    press(DIR_NONE, true, false, false);
    run(READY_TIME + 0.1f);
    CHECK(G.state == GS_PLAYING);

    G.score = 500;
    int old_lives = G.lives;

    cause_collision();

    CHECK(G.state == GS_READY);
    CHECK(G.lives == old_lives - 1);
    CHECK(G.score == 500);

    run(READY_TIME + 0.1f);
    CHECK(G.state == GS_PLAYING);

    press(DIR_NONE, false, false, true);
    CHECK(G.state == GS_PAUSED);

    press(DIR_NONE, false, false, true);
    CHECK(G.state == GS_MENU);

    press(DIR_NONE, true, false, false);

    CHECK(G.state == GS_READY);
    CHECK(G.score == 0);
    CHECK(G.lives == START_LIVES);
    CHECK(G.map.dots_left == G.map.dots_total);

    run(READY_TIME + 0.1f);
    CHECK(G.state == GS_PLAYING);

    G.map.dots_left = 0;
    game_update(&G, 1.f / 60.f);

    CHECK(G.state == GS_LEVEL_CLEAR);

    run(2.1f);
    CHECK(G.state == GS_MENU);
}

static void test_ghost_fsm(void)
{
    puts("ghost fsm");

    new_playing();

    for (int i = 1; i < GHOST_COUNT; i++)
        place(&G.ghosts[i], G.map.ghost_start[i], GST_EATEN);

    place(&G.ghosts[GH_BLINKY], G.player.m.tile, GST_FRIGHTENED);
    G.fright_timer = 100.f;

    int score = G.score;

    game_update(&G, 1.f / 60.f);

    CHECK(G.ghosts[GH_BLINKY].state == GST_EATEN);
    CHECK(G.score == score + 200);
    CHECK(G.lives == START_LIVES);

    bool back = false;

    for (int f = 0; f < 60 * 40 && G.state == GS_PLAYING; f++) {
        game_update(&G, 1.f / 60.f);

        if (G.ghosts[GH_BLINKY].state == GST_CHASE) {
            back = true;
            break;
        }
    }

    CHECK(back);

    new_playing();

    for (int i = 0; i < GHOST_COUNT; i++)
        place(&G.ghosts[i], G.map.ghost_start[i], GST_CHASE);

    G.player.m.tile = G.map.player_start;
    G.player.m.dir = DIR_NONE;
    G.player.m.prog = 0.f;

    G.map.tiles[G.player.m.tile.y][G.player.m.tile.x + 1] = TILE_POWER;
    G.map.dots_left++;

    G.player.desired = DIR_RIGHT;

    for (int f = 0; f < 60 && G.fright_timer <= 0.f; f++)
        game_update(&G, 1.f / 60.f);

    CHECK(G.fright_timer > 0.f);

    int frightened = 0;

    for (int i = 0; i < GHOST_COUNT; i++)
        frightened += G.ghosts[i].state == GST_FRIGHTENED;

    CHECK(frightened == GHOST_COUNT);

    G.fright_timer = 0.05f;
    run(0.2f);

    for (int i = 0; i < GHOST_COUNT; i++)
        CHECK(G.ghosts[i].state == GST_CHASE ||
              G.ghosts[i].state == GST_EATEN);
}

int main(void)
{
    test_map();
    test_map_errors();
    test_bfs();
    test_strategies();
    test_lives();
    test_game_fsm();
    test_ghost_fsm();

    printf("\n%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
