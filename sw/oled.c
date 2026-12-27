/* 128x32 tek renk OLED (SSD1306) ve kucuk yazi */
#include <string.h>
#include "hw.h"
#define W 128
#define H 32
static void send(uint32_t v)
{
#ifndef QEMU_TEST
    while (PL_OLED & 1) ;
    PL_OLED = v;
#else
    extern void ssd1306_model(uint32_t v); ssd1306_model(v);
#endif
}
void oled_goster(uint8_t px[32][128])
{
    static const uint8_t win[] = { 0x21,0,127, 0x22,0,3 };
    for (unsigned i = 0; i < sizeof win; i++) send(win[i]);
    for (int p = 0; p < 4; p++) for (int x = 0; x < W; x++) {
        int v = 0;
        for (int k = 0; k < 8; k++) v |= !!px[p * 8 + k][x] << k;
        send(0x100 | v);
    }
}
void oled_init(void)
{
    static const uint8_t a[] = { 0x8D,0x14, 0xD9,0xF1 };
    static const uint8_t b[] = { 0x81,0x8F, 0xA0, 0xC0, 0xDA,0x00, 0x20,0x00, 0xA4, 0xA6 };
    PL_OLEDPW = 5; delay_us(2000);
    send(0xAE); delay_us(10);
    PL_OLEDPW = 1; delay_us(1000);
    PL_OLEDPW = 5; delay_us(1000);
    for (unsigned i = 0; i < sizeof a; i++) send(a[i]);
    delay_us(10);
    PL_OLEDPW = 7; delay_us(100000);
    for (unsigned i = 0; i < sizeof b; i++) send(b[i]);
    static uint8_t bos[32][128]; oled_goster(bos);
    send(0xAF);                             /* ekrani yak */
}
/* 3x5 harfler: her satir 3 bit, ustten alta */
static const uint16_t font[] = {
    ['A'-'A']=025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,065555,025552,065644,025563,065655,034216,072222,055557,055552,055775,055255,055222,071247 };
static const uint16_t dig[] = { 075557,026227,071747,071717,055711,074717,074757,071111,075757,075717 };
void yazi(uint8_t px[32][128], int x, int y, const char *s, int k)
{
    for (; *s; s++, x += 4 * k) {
        int g = *s >= 'A' && *s <= 'Z' ? font[*s - 'A'] : *s >= '0' && *s <= '9' ? dig[*s - '0'] : *s == ':' ? 002020 : *s == '-' ? 000700 : 0;
        for (int j = 0; j < 5 * k; j++) for (int i = 0; i < 3 * k; i++)
            if (g >> (14 - (j / k * 3 + i / k)) & 1 && x + i < W && y + j < H && x + i >= 0 && y + j >= 0) px[y + j][x + i] = 1;
    }
}
