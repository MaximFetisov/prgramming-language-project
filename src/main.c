#include <SDL2/SDL.h>
#include <stdio.h>

#include "game.h"
#include "render.h"

int main(int argc, char **argv)
{
    const char *level = argc > 1 ? argv[1] : "assets/levels/level1.txt";

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    static Game game;
    char err[160];
    if (!game_init(&game, level, err, sizeof err)) {
        fprintf(stderr, "level error: %s\n", err);
        SDL_Quit();
        return 1;
    }

    int lw, lh;
    render_logical_size(&game, &lw, &lh);

    /* стартовый размер окна ~ 80% экрана, пропорции сохраняются */
    SDL_Rect usable = { 0, 0, 1280, 800 };
    SDL_GetDisplayUsableBounds(0, &usable);
    float s = (float)usable.w * 0.8f / (float)lw;
    float sh = (float)usable.h * 0.8f / (float)lh;
    if (sh < s) s = sh;
    if (s > 2.0f) s = 2.0f;

    SDL_Window *win = SDL_CreateWindow("Pacman",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        (int)((float)lw * s), (int)((float)lh * s),
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(win, lw / 2, lh / 2);

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_RenderSetLogicalSize(ren, lw, lh);

    bool running = true;
    Uint64 last = SDL_GetPerformanceCounter();
    const double freq = (double)SDL_GetPerformanceFrequency();

    while (running && !game.quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) { running = false; continue; }
            if (e.type != SDL_KEYDOWN || e.key.repeat) continue;

            GameInput in = { DIR_NONE, false, false, false };
            switch (e.key.keysym.sym) {
            case SDLK_UP:    case SDLK_w: in.dir = DIR_UP;    break;
            case SDLK_DOWN:  case SDLK_s: in.dir = DIR_DOWN;  break;
            case SDLK_LEFT:  case SDLK_a: in.dir = DIR_LEFT;  break;
            case SDLK_RIGHT: case SDLK_d: in.dir = DIR_RIGHT; break;
            case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: in.confirm = true; break;
            case SDLK_p:      in.pause = true; break;
            case SDLK_ESCAPE: in.back = true;  break;
            default: break;
            }
            game_input(&game, &in);
        }

        Uint64 now = SDL_GetPerformanceCounter();
        double dt = (double)(now - last) / freq;
        last = now;
        if (dt > 0.05) dt = 0.05;
        game_update(&game, (float)dt);

        render_game(ren, &game, (double)now / freq);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
