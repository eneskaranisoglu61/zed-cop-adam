/* Kartin icine hapsolmus cop adamlar. Fizigi FPGA hesaplar; burasi sahneler, tuslar ve cizim. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hw.h"
#include "fizik_pl.h"
enum { K_U = 1, K_D = 2, K_L = 4, K_R = 8, K_C = 16, K_P1 = 32, K_P2 = 64 };
static uint32_t inputs(void)
{
#ifdef QEMU_TEST
    extern uint32_t test_inputs(void); return test_inputs();
#else
    uint32_t mio = R32(0xE000A064);
    return (PL_INPUT & 0xFF1F) | ((mio >> 18) & 3) << 5;
#endif
}
static uint64_t giris;                          /* bu ana kadar tavan acik */
static uint32_t rs = 12345;
static float rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs & 0xFFFF) / 32768.0f - 1; }
#define HIZ(v) ((int32_t)((v) * .001f * Q))     /* piksel/sn -> adim basina Q.20 */
#define IVME(a) ((int32_t)((a) * 1e-6f * Q))    /* piksel/sn^2 */

static float mk;                                /* hareketli kutunun saati, sn */
static int sahne, siradaki;                     /* siradaki: doluysa yerine yenisi gelecek adam */
static const char *const ad[4] = { "BOS ODA", "MERDIVEN", "FIRLATICI", "SUPURGE" };

static void adam(float x, float y, float vx, float vy, float don)
{
    static const float o[NK][2] = { {0,-7.9f},{0,-5},{0,0},{-2,-3.4f},{-3.4f,-1.2f},{2,-3.4f},{3.4f,-1.2f},{-1.2f,2.9f},{-1.6f,6},{1.2f,2.9f},{1.6f,6} };
    int b = F.nb < MAXB ? F.nb++ : siradaki++ % MAXB;
    for (int i = 0; i < NK; i++) {
        pt *p = &F.p[b * NK + i];
        p->x = (int32_t)((x + o[i][0] + rnd() * .1f) * Q); p->y = (int32_t)((y + o[i][1]) * Q);
        p->px = p->x - HIZ(vx - don * o[i][1]); p->py = p->y - HIZ(vy + don * o[i][0]);
    }
    pl_adam_yaz(b); pl_ayar(); giris = timer_us() + 700000;
}
static void kutu_ekle(int i, int x0, int y0, int x1, int y1, int e)
{ F.k[i] = (kutu){ x0 << 20, y0 << 20, x1 << 20, y1 << 20, e, 1 }; }
static void yeni_adam(void)
{
    if (sahne == 1) adam(5, 0, 80 + rnd() * 25, -20, 9 + rnd() * 5);
    else if (sahne == 2) adam(50 + rnd() * 22, -8, rnd() * 12, 30, rnd() * 8);
    else adam(64 + rnd() * 50, -8, rnd() * 30, 30, rnd() * 8);
}
static void sahne_kur(int s)
{
    sahne = s; siradaki = 0; F.nb = 0; mk = 0;
    memset(F.k, 0, sizeof F.k);
    if (s == 1) for (int i = 0; i < 7; i++) kutu_ekle(i, i ? 6 + i * 11 : -40, 10 + i * 3, 17 + i * 11, 40, 7);
    if (s == 2) kutu_ekle(0, 34, 27, 94, 40, 7);
    if (s == 3) kutu_ekle(0, 0, 12, 5, 40, 4);
    pl_kutular(); pl_ayar();
}
/* hareketli kutular: her fizik adiminda (1 ms) azicik ilerler ki itme hizi gercekci olsun */
static int oynak(void) { return sahne >= 2; }
static void kutu_oynat(void)
{
    mk += .001f;
    if (sahne == 2) {                           /* 1,5 sn'de bir ziplayan zemin */
        if (mk > 1.5f) mk = 0;
        float h = mk < .045f ? mk / .045f : mk < .5f ? 1 - (mk - .045f) / .455f : 0;
        F.k[0].y0 = (int32_t)((27 - 7 * h) * Q);
    } else {                                    /* odayi bastan sona supuren duvar */
        float f = fmodf(mk / 5.5f, 2); if (f > 1) f = 2 - f;
        F.k[0].x0 = (int32_t)(f * 122 * Q); F.k[0].x1 = F.k[0].x0 + (5 << 20);
    }
    pl_kutu(0);
}
static float patx, paty, patr;
static void patlat(int yx, int yy)              /* rastgele bir adamin dibinde */
{
    if (!F.nb) return;
    pl_oku(1);
    pt *h = &F.p[(int)((rnd() + 1) * .4999f * F.nb) * NK + HIP];
    patx = h->x / Q + yx * 6 + rnd() * 3; paty = h->y / Q + yy * 6 + rnd() * 2; patr = 2;
    for (int i = 0; i < F.nb * NK; i++) {
        pt *p = &F.p[i]; float dx = p->x / Q - patx, dy = p->y / Q - paty, d = sqrtf(dx * dx + dy * dy) + .5f;
        float v = 5200 / ((d + 5) * (d + 5)) * (4 + rnd()) * .55f; if (v > 330) v = 330;
        p->px -= HIZ(dx / d * v); p->py -= HIZ(dy / d * v);
    }
    for (int b = 0; b < F.nb; b++) pl_adam_yaz(b);
}
static void debelen(void)                       /* canlilar: ara sira bir uzuvlarini savururlar */
{
    static const uint8_t uz[5] = { HEAD, LHA, RHA, LFO, RFO };
    if (!F.nb) return;
    pl_oku(1);
    int b = (int)((rnd() + 1) * .4999f * F.nb), k = uz[(int)((rnd() + 1) * 2.4999f)];
    pt *p = &F.p[b * NK + k];
    p->px -= HIZ(rnd() * 130); p->py -= HIZ(rnd() * 130);
    pl_adam_yaz(b);
}

static void iceri_al(void)                      /* tavanin ustunde kalan varsa hizini bozmadan iceri kaydir */
{
    int okundu = 0;
    for (int b = 0; b < F.nb; b++) {
        int32_t en = 1 << 30; for (int i = 0; i < NK; i++) if (F.p[b * NK + i].y < en) en = F.p[b * NK + i].y;
        if (en > -(1 << 20)) continue;
        if (!okundu) { pl_oku(1); okundu = 1; }
        int32_t d = (3 << 20) - en;
        for (int i = 0; i < NK; i++) { F.p[b * NK + i].y += d; F.p[b * NK + i].py += d; }
        pl_adam_yaz(b);
    }
}

static uint8_t px[32][128];
static void nokta(int x, int y, int v) { if (x >= 0 && y >= 0 && x < 128 && y < 32) px[y][x] = v; }
static void cizgi(const pt *a, const pt *b)
{
    float x = a->x / Q, y = a->y / Q, dx = b->x / Q - x, dy = b->y / Q - y; int n = (int)ceilf(fmaxf(fabsf(dx), fabsf(dy))); if (n < 1) n = 1; if (n > 140) n = 140;
    for (int i = 0; i <= n; i++) nokta(lrintf(x + dx * i / n), lrintf(y + dy * i / n), 1);
}
static void ciz(int tavan)
{
    memset(px, 0, sizeof px);
    for (int x = 0; x < 128; x++) { nokta(x, 31, 1); if (tavan) nokta(x, 0, 1); }
    for (int i = 0; i < 8; i++) if (F.k[i].on) {
        int a = F.k[i].x0 >> 20, b = F.k[i].y0 >> 20, c = F.k[i].x1 >> 20, d = F.k[i].y1 >> 20;
        for (int y = b; y < d; y++) for (int x = a; x < c; x++) nokta(x, y, y == b || x == a || x == c - 1 || y == d - 1 || !((x + y) & 3));
    }
    for (int b = 0; b < F.nb; b++) {
        const pt *p = F.p + b * NK;
        for (int k = 0; k < 10; k++) cizgi(p + F.c[k].a, p + F.c[k].b);
        int x = lrintf(p->x / Q), y = lrintf(p->y / Q);
        for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (abs(i) + abs(j) < 4) nokta(x + i, y + j, abs(i) == 2 || abs(j) == 2);
    }
    if (patr > 0) { for (int a = 0; a < 60; a += 2) nokta(patx + cosf(a * .10472f) * patr, paty + sinf(a * .10472f) * patr, 1); patr += 4; if (patr > 34) patr = 0; }
}

int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
    printf("\n\nCop adamlar - PL ID %08x\n", (unsigned)PL_ID);
#ifndef QEMU_TEST
    if (PL_ID != 0x41444D53) { printf("Yanlis FPGA tasarimi\n"); _Exit(1); }
#endif
    PL_LED = 0xFF; oled_init();
    yazi(px, 17, 4, "COP ADAM", 3); yazi(px, 34, 25, "KARTIN ICINDE", 1); oled_goster(px);
    pl_kur(); F.fs = 5; sahne_kur(0);
    uint64_t son = timer_us(), yazi_bit, kipir, fps_t; while (timer_us() - son < 1500000) ;
    son = kipir = fps_t = timer_us(); yazi_bit = son + 1500000;
    int yx = 0, yy = 1, kare = 0; uint32_t once = 0, sure = 0; float birikim = 0, led = 0, faz = 0;
    for (int i = 0; i < 3; i++) yeni_adam();
    printf("Hazir\n");
    for (;;) {
        while (timer_us() - son < 16000) ;
        uint64_t t = timer_us(); float dt = (t - son) * 1e-6f; son = t; if (dt > .04f) dt = .04f;
        uint32_t in = inputs(), bas = in & ~once; once = in; int sw = in >> 8;
        rs += in + (uint32_t)t;

        if (bas & K_U) yx = 0, yy = -1;
        if (bas & K_D) yx = 0, yy = 1;
        if (bas & K_L) yx = -1, yy = 0;
        if (bas & K_R) yx = 1, yy = 0;
        if (bas & K_C) yeni_adam();
        if (bas & K_P1) patlat(yx, yy);
        if (bas & K_P2) { sahne_kur((sahne + 1) & 3); yx = 0; yy = 1; for (int i = 0; i < (sahne == 1 ? 1 : 3); i++) yeni_adam(); yazi_bit = t + 1200000; }

        float g = sw & 1 ? 26 : 260;                        /* SW0 Ay */
        faz += dt; float ruz = sw >> 2 & 1 ? (sw & 1 ? 70 : 260) * (sinf(faz * 1.7f) + .5f * sinf(faz * 4.1f)) : 0;   /* SW2 ruzgar */
        F.gx = IVME(yx * g + ruz); F.gy = IVME(yy * g);
        F.fs = sw >> 1 & 1 ? 10 : sahne == 1 ? 9 : 5;                        /* SW1 buz */
        F.rubber = sw >> 3 & 1;                             /* SW3 lastik */
        float b = sw >> 5 & 1 ? g * 12.5f : sw >> 6 & 1 ? 0 : g * 6;   /* SW5 kafalar balon; normalde dogrulmaya calisirlar; SW6 baygin */
        F.hx = IVME(-yx * b); F.hy = IVME(-yy * b);
        F.roof = t > giris;                                 /* yeni gelen icin tavan kisa sure acik */
        if (F.roof) iceri_al();
        pl_ayar();

        if (!(sw >> 6 & 1) && t > kipir) { debelen(); kipir = t + 150000 + (int)((rnd() + 1) * 200000); }   /* SW6 baygin */
        birikim += dt * 1000 * (sw >> 4 & 1 ? .15f : 1);    /* SW4 agir cekim */
        int adim = (int)birikim; birikim -= adim;
        int enb = 0;
        if (oynak()) for (int i = 0; i < adim; i++) { kutu_oynat(); pl_basla(1); pl_bekle(); if (F.impact > enb) enb = F.impact; }
        else if (adim) { pl_basla(adim); pl_bekle(); enb = F.impact; }
        pl_oku(0); sure += REG(15);

        ciz(yy != 1);
        if (t < yazi_bit) { int n = strlen(ad[sahne]) * 4 + 3; for (int j = 0; j < 9; j++) { memset(px[j], 0, n + 1); px[j][n] = 1; } for (int i = 0; i <= n; i++) px[8][i] = 1; yazi(px, 2, 2, ad[sahne], 1); }
        oled_goster(px);
        float v = enb / Q * 1000, l = (v - 18) / 16;   /* LED: en sert carpma */
        led -= dt * 14; if (led < 0) led = 0; if (l > led) led = l > 8 ? 8 : l;
        PL_LED = (1u << (int)(led + .5f)) - 1;
        if (++kare, t - fps_t >= 5000000) { printf("%d kare/sn, %d adam, kare basina %u vurus\n", (int)(kare * 1000000ull / (t - fps_t)), F.nb, (unsigned)(sure / kare)); fps_t = t; kare = 0; sure = 0; }
    }
}
