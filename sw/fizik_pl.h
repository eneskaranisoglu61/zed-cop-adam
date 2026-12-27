#pragma once
#include "fizik.h"
extern fizik F;                             /* yazilimdaki kopya; p[] yalniz pl_oku() sonrasi guncel */
void pl_kur(void);                          /* tablolari devreye yukle */
void pl_kutu(int i);
void pl_kutular(void);
void pl_adam_yaz(int b);
void pl_ayar(void);                         /* yercekimi, surtunme, adam sayisi */
void pl_basla(int adim);
void pl_bekle(void);
void pl_oku(int hepsi);                     /* hepsi=0: yalniz x,y */
