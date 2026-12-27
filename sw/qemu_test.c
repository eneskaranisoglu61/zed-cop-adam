/* QEMU testi: zamanlanmis tuslar + SSD1306 modeli (yalniz TEST=1) */
#include <string.h>
#include "hw.h"
#define SW(n) (1u << (8 + (n)))
 /* oda: patlat, yercekimi; merdiven; trambolin; engeller; switch'ler */
static const struct { uint32_t ms, m; } s[] = {
 {0,0},{1800,32},{1900,0},{3000,1},{3100,0},{4300,8},{4400,0},{5600,2},{5700,0},{6300,64},{6400,0},{7600,16},{7700,0},{8800,16},{8900,0},
 {10500,64},{10600,0},{15000,64},{15100,0},{16500,16},{16600,0},{18000,SW(5)},{21000,SW(5)|SW(0)},{23000,SW(0)},{23500,SW(0)|32},{23600,SW(0)},{26000,SW(3)},{26800,SW(3)|32},{26900,SW(3)},{29000,SW(2)},
 {32000,64},{32100,0},{33000,16},{33100,0},{33300,16},{33400,0},{33600,16},{33700,0},{33900,16},{34000,0},{34200,16},{34300,0},{34500,16},{34600,0},{36000,0} };
uint32_t test_inputs(void)
{ static uint64_t t0; if (!t0) t0 = timer_us(); uint32_t t = (timer_us() - t0) / 1000, m = 0;
  for (unsigned i = 0; i < sizeof s / sizeof *s; i++) if (t >= s[i].ms) m = s[i].m; return m; }
void ssd1306_model(uint32_t v)              /* 'ekrani yak' gelmeden goruntu yok; sonuc PL_BASE+0x22000 */
{
    static uint8_t ram[512]; static int on, need, cmd, col, pg, ph;
    volatile uint8_t *o = (volatile uint8_t *)(PL_BASE + 0x22000);
    if (v & 0x100) { ram[pg * 128 + col] = v; if (++col == 128) { col = 0; pg = (pg + 1) & 3; } if (!col && !pg) for (int i = 0; i < 512; i++) o[i] = on ? ram[i] : 0; return; }
    if (need) { need--; if (ph++ == 0) { if (cmd == 0x21) col = v; if (cmd == 0x22) pg = v; } return; }
    cmd = v; ph = 0;
    if (v == 0xAF) on = 1; if (v == 0xAE) on = 0;
    if (v == 0x21 || v == 0x22) need = 2; else if (v == 0x8D || v == 0xD9 || v == 0x81 || v == 0xDA || v == 0x20) need = 1;
}
