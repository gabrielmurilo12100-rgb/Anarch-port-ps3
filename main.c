/* Jogo de ritmo original: musica e graficos gerados pelo proprio codigo */
#include <stdlib.h>
#include <SDL.h>
#include <io/pad.h>

#define RATE 48000
#define STEP (RATE / 4)          /* meio tempo a 120 BPM = 0,25 s */
#define LEAD_IN 8                /* passos antes da musica */
#define STEPS 128
#define SPEED 500                /* pixels por segundo */
#define HIT_Y 110

/* melodia original: nota MIDI, 0 = pausa. Repete a cada 32 passos */
static const int MEL[32] = {
  64,0,67,0, 69,69,0,67,  72,0,71,0, 67,0,0,0,
  62,0,65,0, 69,0,67,65,  64,64,0,67, 60,0,0,0 };
static const int BASS[8] = { 36,36,41,43, 38,38,43,36 };

static volatile Uint32 played = 0;
static float freq[128];

static float square(float t, float f)
{
    float p = t * f;
    return (p - (int)p) < 0.5f ? 1.0f : -1.0f;
}

static void audio(void *u, Uint8 *stream, int len)
{
    Sint16 *out = (Sint16 *)stream;
    int i, n = len / 4;
    for (i = 0; i < n; i++, played++) {
        int s = (int)(played / STEP) - LEAD_IN;
        float v = 0;
        if (s >= 0 && s < STEPS) {
            int in = played % STEP;
            float t = (float)in / RATE, env = 1.0f - (float)in / STEP;
            int m = MEL[s % 32];
            if (m) v += square(t, freq[m + (s >= 64 ? 2 : 0)]) * env * 3500;
            v += square(t, freq[BASS[(s / 4) % 8]]) * env * 2500;
            if (s % 4 == 0 && in < 3000)      /* bumbo */
                v += square(t, 70) * (1.0f - in / 3000.0f) * 6000;
            if (s % 4 == 2 && in < 2000)      /* caixa */
                v += ((int)((played * 1103515245u) >> 16 & 255) - 128) * 30;
        }
        out[2 * i] = out[2 * i + 1] = (Sint16)v;
    }
}

static void box(SDL_Renderer *r, int x, int y, int w, int h, SDL_Color c)
{
    SDL_Rect q = { x, y, w, h };
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
    SDL_RenderFillRect(r, &q);
}

/* seta: 0 esquerda, 1 baixo, 2 cima, 3 direita */
static void arrow(SDL_Renderer *r, int x, int y, int dir, SDL_Color c)
{
    int i;
    for (i = 0; i < 36; i += 3) {
        int h = i * 2 + 3;
        if (dir == 0) box(r, x - 36 + i, y - h / 2, 3, h, c);
        if (dir == 3) box(r, x + 33 - i, y - h / 2, 3, h, c);
        if (dir == 2) box(r, x - h / 2, y - 36 + i, h, 3, c);
        if (dir == 1) box(r, x - h / 2, y + 33 - i, h, 3, c);
    }
}

static void number(SDL_Renderer *r, int x, int y, int value)
{
    static const int SEG[10] = {63,6,91,79,102,109,125,7,127,111};
    static const int P[7][4] = {{4,0,20,4},{24,4,4,20},{24,28,4,20},
        {4,48,20,4},{0,28,4,20},{0,4,4,20},{4,24,20,4}};
    SDL_Color w = {255,255,255,255};
    int i;
    do {
        int m = SEG[value % 10];
        for (i = 0; i < 7; i++)
            if (m >> i & 1) box(r, x + P[i][0], y + P[i][1], P[i][2], P[i][3], w);
        x -= 38;
        value /= 10;
    } while (value);
}

/* personagem original: um robozinho quadrado */
static void robot(SDL_Renderer *r, int x, int y, SDL_Color c)
{
    SDL_Color k = {20,20,30,255};
    box(r, x - 50, y, 100, 90, c);
    box(r, x - 30, y + 20, 18, 18, k);
    box(r, x + 12, y + 20, 18, 18, k);
    box(r, x - 25, y + 60, 50, 10, k);
    box(r, x - 35, y + 90, 20, 50, c);
    box(r, x + 15, y + 90, 20, 50, c);
}

int main(int argc, char **argv)
{
    static const SDL_Color COL[4] = {
        {200,80,220,255},{60,190,255,255},{80,220,100,255},{240,80,80,255} };
    SDL_Color grey = {90,90,110,255}, rival = {230,140,40,255};
    SDL_Color hero = {60,200,190,255}, white = {255,255,255,255};
    int lane[STEPS], done[STEPS];
    int score = 0, combo = 0, life = 50, running = 1, restart = 1, i;
    int held[6] = {0}, old[6] = {0};
    padData pad;
    SDL_AudioSpec want;
    SDL_AudioDeviceID dev;
    SDL_Event ev;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) return 1;
    SDL_Window *win = SDL_CreateWindow("Ritmo", 0, 0, 1280, 720, 0);
    SDL_Renderer *r = SDL_CreateRenderer(win, -1, 0);
    ioPadInit(7);

    freq[0] = 0;
    freq[1] = 8.66f;
    for (i = 2; i < 128; i++) freq[i] = freq[i - 1] * 1.059463f;

    SDL_zero(want);
    want.freq = RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = audio;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);

    while (running) {
        padInfo info;
        Uint32 now;
        int press[4];

        if (restart) {
            SDL_LockAudioDevice(dev);
            played = 0;
            SDL_UnlockAudioDevice(dev);
            for (i = 0; i < STEPS; i++) {
                int m = MEL[i % 32];
                lane[i] = m ? m % 4 : -1;
                done[i] = 0;
            }
            score = combo = restart = 0;
            life = 50;
            SDL_PauseAudioDevice(dev, 0);
        }

        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT) running = 0;

        ioPadGetInfo(&info);
        if (info.status[0] && ioPadGetData(0, &pad) == 0 && pad.len > 0) {
            held[0] = pad.BTN_LEFT || pad.BTN_SQUARE;
            held[1] = pad.BTN_DOWN || pad.BTN_CROSS;
            held[2] = pad.BTN_UP || pad.BTN_TRIANGLE;
            held[3] = pad.BTN_RIGHT || pad.BTN_CIRCLE;
            held[4] = pad.BTN_START;
            held[5] = pad.BTN_SELECT;
        }
        for (i = 0; i < 4; i++) press[i] = held[i] && !old[i];
        if (held[4] && !old[4]) restart = 1;
        if (held[5]) running = 0;
        for (i = 0; i < 6; i++) old[i] = held[i];

        now = played;
        for (i = 0; i < STEPS; i++) {
            int diff;
            if (lane[i] < 0 || done[i]) continue;
            diff = (int)now - (i + LEAD_IN) * STEP;
            if (press[lane[i]] && diff > -RATE * 15 / 100 && diff < RATE * 15 / 100) {
                done[i] = 1;
                press[lane[i]] = 0;
                combo++;
                score += (abs(diff) < RATE * 6 / 100 ? 100 : 50) + combo;
                if (life < 100) life += 3;
            } else if (diff >= RATE * 15 / 100) {
                done[i] = 2;
                combo = 0;
                life -= 4;
                if (life < 0) life = 0;
            }
        }

        SDL_SetRenderDrawColor(r, 25, 20, 45, 255);
        SDL_RenderClear(r);

        i = (now / (STEP * 2)) % 2 ? 8 : 0;
        robot(r, 220, 420 + i, rival);
        robot(r, 1060, 428 - i, hero);

        for (i = 0; i < 4; i++)
            arrow(r, 490 + i * 100, HIT_Y, i, held[i] ? white : grey);
        for (i = 0; i < STEPS; i++) {
            int y;
            if (lane[i] < 0 || done[i] == 1) continue;
            y = HIT_Y + (int)(((i + LEAD_IN) * STEP - (int)now) * (float)SPEED / RATE);
            if (y > -40 && y < 760) arrow(r, 490 + lane[i] * 100, y, lane[i], COL[lane[i]]);
        }

        box(r, 340, 660, 600, 24, rival);
        box(r, 940 - life * 6, 660, life * 6, 24, hero);
        number(r, 1200, 30, score);
        number(r, 140, 30, combo);

        /* fim da musica: barra verde = venceu, vermelha = perdeu */
        if (now > (STEPS + LEAD_IN + 4) * STEP)
            box(r, 440, 340, 400, 40, life >= 50 ? COL[2] : COL[3]);

        SDL_RenderPresent(r);
        SDL_Delay(5);
    }

    SDL_CloseAudioDevice(dev);
    ioPadEnd();
    SDL_Quit();
    return 0;
}
