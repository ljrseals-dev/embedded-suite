CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -Wpedantic -g -std=c11 -D_POSIX_C_SOURCE=200809L
INC     = -Icommon -Ifirmware -Iport
CORE    = firmware/main.c firmware/vm.c firmware/vfs.c firmware/hw_hal.c \
          firmware/console.c firmware/loader.c common/image.c

TARGET  = firmware_sim
VM_TEST = tests/test_vm

.PHONY: all run test clean check-stm32 stm32
all: $(TARGET)

$(TARGET): $(CORE) port/port_sim.c
	$(CC) $(CFLAGS) $(INC) -o $@ $(CORE) port/port_sim.c

$(VM_TEST): tests/test_vm.c tests/vm_console_stub.c firmware/vm.c common/vm.h common/opcodes.h
	$(CC) $(CFLAGS) $(INC) -o $@ tests/test_vm.c tests/vm_console_stub.c firmware/vm.c

example.bin: host/compiler.py example.asm
	python3 host/compiler.py example.asm example.bin

# the sim's "flash" is just the image file
flash.img: example.bin
	cp example.bin flash.img

run: $(TARGET) flash.img
	./$(TARGET)

test: $(TARGET) $(VM_TEST)
	./$(VM_TEST)
	sh tests/run_tests.sh

# Syntax-check the register-level STM32 port on the host using a stub header
check-stm32:
	$(CC) -std=c11 -Wall -Wextra -fsyntax-only -Itests/stub $(INC) port/port_stm32f4.c

# Real target build (supply your toolchain pieces):
#   make stm32 CMSIS_INC="-I.../CMSIS/Include -I.../Device/ST/STM32F4xx/Include" \
#              DEFS=-DSTM32F446xx STARTUP=startup_stm32f446xx.s LDSCRIPT=STM32F446RETx_FLASH.ld
ARM = arm-none-eabi
stm32:
	@test -n "$(CMSIS_INC)" -a -n "$(STARTUP)" -a -n "$(LDSCRIPT)" || \
	  { echo "set CMSIS_INC, DEFS, STARTUP, LDSCRIPT (see Makefile comment)"; exit 1; }
	$(ARM)-gcc -mcpu=cortex-m4 -mthumb -Os -g -std=c11 -ffunction-sections -fdata-sections \
	  $(DEFS) $(CMSIS_INC) $(INC) $(CORE) port/port_stm32f4.c $(STARTUP) \
	  -T$(LDSCRIPT) -Wl,--gc-sections --specs=nano.specs --specs=nosys.specs -o firmware.elf
	$(ARM)-objcopy -O binary firmware.elf firmware.bin

clean:
	rm -f $(TARGET) $(VM_TEST) flash.img example.bin firmware.elf firmware.bin tests/*.tmp
