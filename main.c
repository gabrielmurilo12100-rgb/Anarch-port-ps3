/* Anarch (drummyfish, CC0) - parte do PS3. Primeira versao, sem som. */
#include <stdint.h>
#include <string.h>
#include <SDL.h>
#include <io/pad.h>

#define W 320
#define H 240
#define SFG_SCREEN_RESOLUTION_X W
#define SFG_SCREEN_RESOLUTION_Y H
#define SFG_FPS 30
#define SFG_CAN_EXIT 1

#include "anarch/game.h"

static uint32_t screen[W * H];
static padData pad;

int8_t SFG_keyPressed(uint8_t key)
{
    int lx = pad.ANA_L_H, ly = pad.ANA_L_V, rx = pad.ANA_R_H;
    switch (key)
    {
        case SFG_KEY_UP:    return pad.BTN_UP || ly < 64;
        case SFG_KEY_DOWN:  return pad.BTN_DOWN || ly > 192;
        case SFG_KEY_LEFT:  return pad.BTN_LEFT || rx < 64;
        case SFG_KEY_RIGHT: return pad.BTN_RIGHT || rx > 192;
        case SFG_KEY_STRAFE_LEFT:  return pad.BTN_L1 || lx < 64;
        case SFG_KEY_STRAFE_RIGHT: return pad.BTN_R1 || lx > 192;
        case SFG_KEY_A:     return pad.BTN_CROSS || pad.BTN_R2;
        case SFG_KEY_B:     return pad.BTN_CIRCLE;
        case SFG_KEY_C:     return pad.BTN_SQUARE;
        case SFG_KEY_JUMP:  return pad.BTN_TRIANGLE;
        case SFG_KEY_MAP:   return pad.BTN_SELECT;
        case SFG_KEY_MENU:  return pad.BTN_START;
        case SFG_KEY_NEXT_WEAPON:     return pad.BTN_R3;
        case SFG_KEY_PREVIOUS_WEAPON: return pad.BTN_L3;
        default: return 0;
    }
}

void SFG_setPixel(uint16_t x, uint16_t y, uint8_t colorIndex)
{
    uint16_t c = paletteRGB565[colorIndex];
    screen[y * W + x] = 0xff000000u | ((c & 0xf800) << 8)
        | ((c & 0x07e0) << 5) | ((c & 0x001f) << 3);
}

void SFG_getMouseOffset(int16_t *x, int16_t *y) { *x = 0; *y = 0; }
uint32_t SFG_getTimeMs(void) { return SDL_GetTicks(); }
void SFG_sleepMs(uint16_t ms) { SDL_Delay(ms); }
void SFG_playSound(uint8_t s, uint8_t v) { (void)s; (void)v; }
void SFG_setMusic(uint8_t v) { (void)v; }
void SFG_processEvent(uint8_t e, uint8_t d) { (void)e; (void)d; }
void SFG_save(uint8_t data[SFG_SAVE_SIZE]) { (void)data; }
uint8_t SFG_load(uint8_t data[SFG_SAVE_SIZE]) { (void)data; return 0; }

int main(int argc, char **argv)
{
    SDL_Event ev;
    SDL_Rect dst = { 160, 0, 960, 720 };
    int running = 1;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Window *win = SDL_CreateWindow("Anarch", 0, 0, 1280, 720, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, 0);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, W, H);

    memset(&pad, 0, sizeof(pad));
    pad.ANA_L_H = pad.ANA_L_V = pad.ANA_R_H = 128;
    ioPadInit(7);
    SFG_init();

    while (running)
    {
        padInfo info;
        padData novo;

        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT) running = 0;

        ioPadGetInfo(&info);
        if (info.status[0] && ioPadGetData(0, &novo) == 0 && novo.len > 0)
            pad = novo;

        if (!SFG_mainLoopBody()) running = 0;

        SDL_UpdateTexture(tex, NULL, screen, W * sizeof(uint32_t));
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, &dst);
        SDL_RenderPresent(ren);
    }

    ioPadEnd();
    SDL_Quit();
    return 0;
}
