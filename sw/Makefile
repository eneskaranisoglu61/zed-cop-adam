# sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi make     Cikti: ../prebuilt/cop_adam.elf   (TEST=1 -> QEMU)
CC = arm-none-eabi-gcc
B := $(if $(TEST),build-qemu,build)
OUT := $(if $(TEST),$(B)/cop_adam.elf,../prebuilt/cop_adam.elf)
CFLAGS = -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -marm -O2 -std=gnu99 -Wall -Wno-misleading-indentation -MMD $(if $(TEST),-DQEMU_TEST)
SRC := main.c fizik_pl.c fizik_tablo.c oled.c bsp.c $(if $(TEST),fizik_model.c qemu_test.c)
OBJ := $(SRC:%.c=$(B)/%.o) $(B)/start.o
$(OUT): $(OBJ) link.ld
	$(CC) $(CFLAGS) -nostartfiles -T link.ld -o $@ $(OBJ) -lm
$(B)/%.o: %.c ; @mkdir -p $(@D); $(CC) $(CFLAGS) -c $< -o $@
$(B)/%.o: %.S ; @mkdir -p $(@D); $(CC) $(CFLAGS) -c $< -o $@
clean: ; rm -rf build build-qemu
-include $(OBJ:.o=.d)
