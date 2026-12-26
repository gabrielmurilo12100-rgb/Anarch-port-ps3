#include <SDL.h>

/* Teste: tela verde por 10 segundos e depois volta ao menu */
int main(int argc, char **argv)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;

    SDL_Window *win = SDL_CreateWindow("Anarch", 0, 0, 1280, 720, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, 0);
    Uint32 start = SDL_GetTicks();
    SDL_Event ev;
    int running = 1;

    while (running && SDL_GetTicks() - start < 10000)
    {
        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT) running = 0;

        SDL_SetRenderDrawColor(ren, 0, 160, 60, 255);
        SDL_RenderClear(ren);
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
