#pragma once
#include <stdint.h>
#ifdef QEMU_TEST                    /* emulatorde PL yok: yazmaclar RAM'e, fizik fizik_model.c'ye gider */
#define PL_BASE   0x18000000u
#else
#define PL_BASE   0x43C00000u
#endif
#define R32(a)     (*(volatile uint32_t *)(a))
#define REG(n)     R32(PL_BASE + 0x21000u + 4u * (n))
#define PL_ID     REG(0)
#define PL_INPUT  REG(2)
#define PL_LED    REG(3)
#define PL_OLED   REG(5)
#define PL_OLEDPW REG(6)

uint64_t timer_us(void);
void delay_us(uint32_t us);

void oled_init(void);
void oled_goster(uint8_t px[32][128]);
void yazi(uint8_t px[32][128], int x, int y, const char *s, int k);
