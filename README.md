# Kartın içine hapsolmuş çöp adamlar

ZedBoard'un 128x32 OLED ekranında yaşayan çöp adamlar. Puan yok, amaç yok: yerçekimini çevir, patlat, merdivenden yuvarla.

Fizik motoru yazılım değil, **FPGA devresi**: her milisaniyede her adamın 11 noktasını hareket ettirir, 18 eklem bağını çözer, adam-adam ve duvar çarpışmalarını hesaplar. ARM işlemci yalnızca tuşlara bakar, sahneyi kurar ve ekrana çizer. İşletim sistemi yok.

> **Durum:** Gerçek ZedBoard'da (Rev F) çalışıyor.

## Gerçek kartta

![Çöp adamlar merdivenin üstünde ve basamaklarında](docs/kart-merdiven-2.jpg)

![Çöp adamlar merdivenin dibine yığılmış](docs/kart-merdiven-1.jpg)

## Hareketli hali (emülatör kaydı)

![Emülatörden kayıt](docs/emulator.gif)

## Çalıştırma (Ubuntu)
SD kartı çıkar (ya da MIO2-MIO6 jumper'larını GND'ye al), USB'yi **PROG** portuna tak, kartı aç.

```bash
./1_derle.sh    # bir kez: FPGA derlemesi
./2_oyna.sh     # kartı her açtığında
```

Vivado `~/vivadoo`, `/tools/Xilinx`, `/opt/Xilinx` ve `~/Xilinx` altında aranır; başka yerdeyse `XILINX_KOK=/yol ./1_derle.sh`. İlk kurulumda USB sürücüsü için `./0_kur.sh`.

## Tuşlar
| Tuş | Ne olur |
|---|---|
| BTNU / BTND / BTNL / BTNR | yerçekimini o yöne çevir |
| BTNC (orta) | yeni adam düşür (en çok 8, sonra en eskinin yerine gelir) |
| PB1 (BTN8) | patlat |
| PB2 (BTN9) | sahne: boş oda, merdiven, fırlatıcı, süpürge |
| SW0 | Ay yerçekimi |
| SW1 | buz |
| SW2 | rüzgâr |
| SW3 | lastik adamlar |
| SW4 | ağır çekim |
| SW5 | kafalar balon: havalanırlar |
| SW6 | bayılt: doğrulmaya çalışmazlar |

LED'ler son çarpmanın şiddetini gösterir. SW7 boş. Kırmızı tuşlara basma: PROG tasarımı siler, PS-RST işlemciyi resetler.

## Nasıl çalışıyor
- `hw/rtl/fizik_motoru.v`: Verlet hareket, karekök almadan çözülen eklemler, vuruş başına bir çift tarayan adam-adam çarpışması, kutu ve duvarlar. Adım 1 ms, adımda 3 tekrar.
- `hw/rtl/cop_adam.v`: AXI, tuşlar, LED'ler, OLED hattı.
- `sw/`: sahneler ve çizim. `sw/fizik_model.c` devrenin bit-bit aynı C modeli.
- `hw/sim/calistir.sh`: devreyi modelle karşılaştırır (verilator). `make -C sw TEST=1`: QEMU sürümü.
- Derlemeden sonra ayrıntılar `prebuilt/cip_doluluk.txt` ve `prebuilt/zamanlama.txt` dosyalarına yazılır.

Vivado 2024.1 ile XC7Z020'de ölçülen kullanım (83 MHz, zamanlama payı +1,7 ns): 4.287 LUT (%8), 2.496 yazmaç (%2), 8 DSP (%4).

VGA ve HDMI çıkışı bu projede yok, ses de yok.

Lisans: MIT
