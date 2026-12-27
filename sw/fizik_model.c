/* FPGA fizik motorunun bit-bit ayni C modeli */
#include "fizik.h"
static void coz(fizik *f, int a, int b, int32_t l2, int tip)      /* tip 0 eklem, 1 yumusak alt sinir, 2 iki adam carpismasi */
{
    int32_t dx = f->p[b].x - f->p[a].x, dy = f->p[b].y - f->p[a].y;
    int64_t ex = dx >> 10, ey = dy >> 10;
    int64_t d2 = ex * ex + ey * ey;
    if (tip && d2 >= l2) return;
    int32_t k = (int32_t)(((int64_t)l2 << 16) / (d2 + l2)) - 32768;
    k = tip == 1 ? k >> 2 : tip == 2 ? (k * 3) >> 2 : f->rubber ? k >> 4 : k;
    int32_t cx = (int64_t)dx * k >> 16, cy = (int64_t)dy * k >> 16;
    f->p[a].x -= cx; f->p[a].y -= cy; f->p[b].x += cx; f->p[b].y += cy;
}
static int32_t kis(int32_t v) { v -= v >> 11; return v > 524287 ? 524287 : v < -524288 ? -524288 : v; }
static void vur(fizik *f, int32_t *n, int32_t *pn, int32_t *t, int32_t *pt_, int neg, int32_t hedef, int e)
{
    int32_t v = hedef - *pn, s = *t - *pt_, o = neg ? -v : v;
    if (o < 0) { if (-o > f->impact) f->impact = -o; v = -(int32_t)((int64_t)v * e >> 4); }
    s -= s >> f->fs;
    *n = hedef; *pn = hedef - v; *pt_ = *t - s;
}
void fizik_model(fizik *f, int n)
{
    int np = f->nb * NK; f->impact = 0;
    while (n--) {
        for (int i = 0; i < np; i++) {
            pt *p = &f->p[i]; int h = i % NK == HEAD;
            int32_t vx = kis(p->x - p->px), vy = kis(p->y - p->py);
            p->px = p->x; p->py = p->y;
            p->x += vx + f->gx + (h ? f->hx : 0); p->y += vy + f->gy + (h ? f->hy : 0);
        }
        for (int it = 0; it < 3; it++) {
            for (int b = 0; b < f->nb; b++) for (int k = 0; k < 18; k++)
                coz(f, b * NK + f->c[k].a, b * NK + f->c[k].b, f->c[k].l2, f->c[k].min);
            for (int i = 0; i < np; i++) for (int j = (i / NK + 1) * NK; j < np; j++) {
                int32_t rs = f->r[i % NK] + f->r[j % NK], dx = f->p[j].x - f->p[i].x, dy = f->p[j].y - f->p[i].y;
                if ((dx < 0 ? -dx : dx) < rs && (dy < 0 ? -dy : dy) < rs) coz(f, i, j, f->pl2[(i % NK) << 4 | j % NK], 2);
            }
            for (int i = 0; i < np; i++) {
                pt p = f->p[i]; int32_t r = f->r[i % NK];
                if (p.x < r)                          vur(f, &p.x, &p.px, &p.y, &p.py, 0, r, 7);
                if (p.x > (127 << 20) - r)            vur(f, &p.x, &p.px, &p.y, &p.py, 1, (127 << 20) - r, 7);
                int32_t top = f->roof ? r : r - (30 << 20);
                if (p.y < top)                        vur(f, &p.y, &p.py, &p.x, &p.px, 0, top, 7);
                if (p.y > (31 << 20) - r)             vur(f, &p.y, &p.py, &p.x, &p.px, 1, (31 << 20) - r, 7);
                for (int b = 0; b < 8; b++) {
                    kutu *k = &f->k[b]; if (!k->on) continue;
                    int32_t L = k->x0 - r, R = k->x1 + r, T = k->y0 - r, B = k->y1 + r;
                    int32_t a = p.x - L, c = R - p.x, d = p.y - T, e = B - p.y;
                    if (a <= 0 || c <= 0 || d <= 0 || e <= 0) continue;
                    if (d <= a && d <= c && d <= e) vur(f, &p.y, &p.py, &p.x, &p.px, 1, T, k->e);
                    else if (a <= c && a <= e)      vur(f, &p.x, &p.px, &p.y, &p.py, 1, L, k->e);
                    else if (c <= e)                vur(f, &p.x, &p.px, &p.y, &p.py, 0, R, k->e);
                    else                            vur(f, &p.y, &p.py, &p.x, &p.px, 0, B, k->e);
                }
                f->p[i] = p;
            }
        }
    }
}
