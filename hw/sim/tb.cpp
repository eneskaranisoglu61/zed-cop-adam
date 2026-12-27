// Fizik devresini C modeliyle bit-bit karsilastirir (Verilator)
#include "Vcop_adam.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include "fizik.h"
}
static Vcop_adam *d; static uint64_t cyc;
static void tick() { d->s_axi_aclk = 0; d->eval(); d->s_axi_aclk = 1; d->eval(); cyc++; }
static void wr(uint32_t a, uint32_t v) { d->s_axi_awaddr = a; d->s_axi_wdata = v; d->s_axi_wstrb = 15; d->s_axi_awvalid = d->s_axi_wvalid = 1; d->eval(); while (!d->s_axi_awready) { tick(); d->eval(); } tick(); d->s_axi_awvalid = d->s_axi_wvalid = 0; tick(); }
static uint32_t rd(uint32_t a) { d->s_axi_araddr = a; d->s_axi_arvalid = 1; d->eval(); while (!d->s_axi_arready) { tick(); d->eval(); } tick(); d->s_axi_arvalid = 0; d->eval(); while (!d->s_axi_rvalid) { tick(); d->eval(); } uint32_t v = d->s_axi_rdata; tick(); return v; }
#define REG(n) (0x21000 + 4 * (n))
static int rn(int a, int b) { return a + rand() % (b - a + 1); }
int main(int argc, char **argv)
{
    static fizik f; int bad = 0, nt = argc > 1 ? atoi(argv[1]) : 40; d = new Vcop_adam; d->s_axi_bready = d->s_axi_rready = 1; d->btn = 0x12; d->sw = 0xA5;
    d->s_axi_aresetn = 0; for (int i = 0; i < 20; i++) tick(); d->s_axi_aresetn = 1; tick();
    if (rd(REG(0)) != 0x41444D53 || rd(REG(2)) != 0xA512) { printf("ID/INPUT yanlis\n"); bad++; }
    wr(REG(6), 7); if (d->oled_vdd || d->oled_vbat || !d->oled_res) { printf("OLED guc yanlis\n"); bad++; }
    static const int by[3] = { 0x0AE, 0x1A5, 0x0AF };
    for (int q : by) { wr(REG(5), q); int v = 0, n = 0, o = d->oled_sclk; for (int i = 0; i < 200; i++) { tick(); if (d->oled_sclk && !o) { v = v << 1 | d->oled_sdin; n++; } o = d->oled_sclk; } if (n != 8 || v != (q & 255) || d->oled_dc != q >> 8) { printf("OLED bayt yanlis\n"); bad++; } }
    fizik_tablo(&f);
    for (int i = 0; i < 18; i++) { wr(0x1000 + i * 8, f.c[i].min << 8 | f.c[i].b << 4 | f.c[i].a); wr(0x1004 + i * 8, f.c[i].l2); }
    for (int i = 0; i < 16; i++) wr(0x2000 + i * 4, f.r[i]);
    for (int i = 0; i < 256; i++) wr(0x3000 + i * 4, f.pl2[i]);
    srand(5); uint64_t tc = 0, ts = 0, mx = 0;
    for (int t = 0; t < nt; t++) {
        f.nb = t < 3 ? t + 1 : rn(1, 8); f.fs = rn(3, 9); f.rubber = rn(0, 3) == 0; f.roof = rn(0, 1);
        f.gx = rn(-350, 350); f.gy = rn(-350, 350); f.hx = rn(0, 2) ? 0 : rn(-3000, 3000); f.hy = rn(0, 2) ? 0 : rn(-3000, 3000);
        for (int b = 0; b < 8; b++) { kutu *k = &f.k[b]; k->on = rn(0, 2) == 0; k->x0 = rn(0, 110) << 20; k->x1 = k->x0 + (rn(3, 30) << 20); k->y0 = rn(5, 28) << 20; k->y1 = k->y0 + (rn(2, 20) << 20); k->e = rn(4, 22);
            wr(0x4000 + b * 32, k->x0); wr(0x4004 + b * 32, k->y0); wr(0x4008 + b * 32, k->x1); wr(0x400C + b * 32, k->y1); wr(0x4010 + b * 32, k->on << 5 | k->e); }
        for (int i = 0; i < f.nb * NK; i++) { pt *p = &f.p[i]; int cx = 15 + (i / NK) * 13; p->x = (cx << 20) + rn(-6 << 20, 6 << 20); p->y = rn(-10 << 20, 34 << 20); p->px = p->x - rn(-150000, 150000); p->py = p->y - rn(-150000, 150000);
            wr(i * 16, p->x); wr(i * 16 + 4, p->y); wr(i * 16 + 8, p->px); wr(i * 16 + 12, p->py); }
        wr(REG(8), f.gx); wr(REG(9), f.gy); wr(REG(10), f.hx); wr(REG(11), f.hy); wr(REG(12), f.roof << 9 | f.rubber << 8 | f.fs << 4 | f.nb);
        for (int part = 0; part < 3; part++) {
            int n = part == 0 ? 1 : part == 1 ? 7 : 40; fizik_model(&f, n); wr(REG(13), n);
            uint64_t c0 = cyc; while (rd(REG(13)) & 1) if (cyc - c0 > 50000000) { printf("TAKILDI\n"); return 1; }
            int e = 0; for (int i = 0; i < f.nb * NK; i++) { pt q = { (int)rd(i * 16), (int)rd(i * 16 + 4), (int)rd(i * 16 + 8), (int)rd(i * 16 + 12) }, *p = &f.p[i];
                if (q.x != p->x || q.y != p->y || q.px != p->px || q.py != p->py) if (e++ < 2) printf("  kosu %d nokta %d: rtl %d %d %d %d / c %d %d %d %d\n", t, i, q.x, q.y, q.px, q.py, p->x, p->y, p->px, p->py); }
            if ((int)rd(REG(14)) != f.impact) { e++; printf("  impact farkli\n"); }
            uint64_t c = rd(REG(15)); tc += c; ts += n; if (n == 40 && c / 40 > mx) mx = c / 40;
            if (e) { printf("kosu %d (nb=%d) adim %d: %d fark\n", t, f.nb, n, e); if (++bad > 3) return 1; }
        }
    }
    printf("%d kosu, adim basina ort. %.0f, en cok %.0f vurus -> %s\n", nt, tc / (double)ts, (double)mx, bad ? "BASARISIZ" : "HEPSI AYNI"); return bad != 0;
}
