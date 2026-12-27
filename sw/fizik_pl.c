/* Fizik motorunun surucusu */
#include <stdio.h>
#include <stdlib.h>
#include "hw.h"
#include "fizik_pl.h"
fizik F;
#ifdef QEMU_TEST
static fizik D;                             /* emulatorde "devre" */
void pl_kur(void) { fizik_tablo(&F); D = F; }
void pl_kutu(int i) { D.k[i] = F.k[i]; }
void pl_adam_yaz(int b) { for (int i = b * NK; i < (b + 1) * NK; i++) D.p[i] = F.p[i]; }
void pl_ayar(void) { D.gx = F.gx; D.gy = F.gy; D.hx = F.hx; D.hy = F.hy; D.nb = F.nb; D.fs = F.fs; D.rubber = F.rubber; D.roof = F.roof; }
void pl_basla(int n) { fizik_model(&D, n); }
void pl_bekle(void) { F.impact = D.impact; }
void pl_oku(int h) { for (int i = 0; i < F.nb * NK; i++) if (h) F.p[i] = D.p[i]; else { F.p[i].x = D.p[i].x; F.p[i].y = D.p[i].y; } }
#else
#define M(a) R32(PL_BASE + (a))
void pl_kur(void)
{
    fizik_tablo(&F);
    for (int i = 0; i < 18; i++) { M(0x1000 + i * 8) = F.c[i].min << 8 | F.c[i].b << 4 | F.c[i].a; M(0x1004 + i * 8) = F.c[i].l2; }
    for (int i = 0; i < 16; i++) M(0x2000 + i * 4) = F.r[i];
    for (int i = 0; i < 256; i++) M(0x3000 + i * 4) = F.pl2[i];
}
void pl_kutu(int i) { kutu *k = &F.k[i]; uint32_t a = 0x4000 + i * 32; M(a) = k->x0; M(a + 4) = k->y0; M(a + 8) = k->x1; M(a + 12) = k->y1; M(a + 16) = k->on << 5 | k->e; }
void pl_adam_yaz(int b) { for (int i = b * NK; i < (b + 1) * NK; i++) { pt *p = &F.p[i]; uint32_t a = i * 16; M(a) = p->x; M(a + 4) = p->y; M(a + 8) = p->px; M(a + 12) = p->py; } }
void pl_ayar(void) { REG(8) = F.gx; REG(9) = F.gy; REG(10) = F.hx; REG(11) = F.hy; REG(12) = F.roof << 9 | F.rubber << 8 | F.fs << 4 | F.nb; }
void pl_basla(int n) { __asm__ volatile("dsb"); REG(13) = n; __asm__ volatile("dsb"); }
void pl_bekle(void)
{
    uint64_t t = timer_us();
    while (REG(13) & 1) if (timer_us() - t > 300000) { printf("Fizik motoru cevap vermiyor\n"); _Exit(1); }
    F.impact = REG(14);
}
void pl_oku(int h) { for (int i = 0; i < F.nb * NK; i++) { uint32_t a = i * 16; F.p[i].x = M(a); F.p[i].y = M(a + 4); if (h) { F.p[i].px = M(a + 8); F.p[i].py = M(a + 12); } } }
#endif
void pl_kutular(void) { for (int i = 0; i < 8; i++) pl_kutu(i); }
