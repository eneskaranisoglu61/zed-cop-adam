#pragma once
#include <stdint.h>
/* Konumlar Q11.20 piksel. Bir adim = 1 ms. */
#define Q 1048576.0f
#define NK 11                               /* adam basina nokta */
#define MAXB 8
#define MAXP (NK * MAXB)
enum { HEAD, NECK, HIP, LEL, LHA, REL, RHA, LKN, LFO, RKN, RFO };
typedef struct { int32_t x, y, px, py; } pt;
typedef struct { uint8_t a, b, min; int32_t l2; } bag;
typedef struct { int32_t x0, y0, x1, y1; int e, on; } kutu;   /* e: sekme /16 */
typedef struct {
    pt p[128]; bag c[18]; int32_t r[16], pl2[256]; kutu k[8];
    int32_t gx, gy, hx, hy;                 /* ivme (px/adim^2, Q.20); h: yalniz kafa */
    int nb, fs, rubber, roof;
    int32_t impact;
} fizik;
void fizik_tablo(fizik *f);
void fizik_model(fizik *f, int n);          /* hw/rtl/fizik_motoru.v ile bit-bit ayni */
