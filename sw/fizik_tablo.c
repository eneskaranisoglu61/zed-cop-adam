/* Adamin olculeri: yaricaplar, eklem boylari */
#include "fizik.h"
void fizik_tablo(fizik *f)
{
    static const float R[NK] = { 2.3f, .8f, 1, .6f, .7f, .6f, .7f, .7f, .8f, .7f, .8f };
    static const struct { uint8_t a, b; float l; uint8_t min; } C[18] = {
        {HEAD,NECK,2.9f,0},{NECK,HIP,5,0},{NECK,LEL,2.8f,0},{LEL,LHA,2.8f,0},{NECK,REL,2.8f,0},{REL,RHA,2.8f,0},
        {HIP,LKN,3.1f,0},{LKN,LFO,3.1f,0},{HIP,RKN,3.1f,0},{RKN,RFO,3.1f,0},
        {HEAD,HIP,6.8f,1},{LHA,RHA,2.2f,1},{LFO,RFO,2.4f,1},{LKN,RKN,1.4f,1},{NECK,LKN,5.6f,1},{NECK,RKN,5.6f,1},{HIP,LFO,4,1},{HIP,RFO,4,1} };
    for (int i = 0; i < 16; i++) f->r[i] = i < NK ? (int32_t)(R[i] * Q) : 0;
    for (int i = 0; i < 256; i++) { int a = i >> 4, b = i & 15; float s = a < NK && b < NK ? R[a] + R[b] : 0; f->pl2[i] = (int32_t)(s * s * Q); }
    for (int i = 0; i < 18; i++) { f->c[i].a = C[i].a; f->c[i].b = C[i].b; f->c[i].min = C[i].min; f->c[i].l2 = (int32_t)(C[i].l * C[i].l * Q); }
}
