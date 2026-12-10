# Embedded Suite – Systems Programming Foundations

This monorepo demonstrates the core concepts from classic C systems programming:

- **Complex pointer declarations & function-pointer dispatch tables** (Image 1)
- **Low-level file I/O and CLI argument handling** (Image 2)

It combines them into a working **Virtual File System (VFS)** + **Stack-based Virtual Machine (VM)** that runs as a firmware simulation on a host PC. The same architecture maps directly to bare-metal microcontrollers (STM32, ESP32, etc.).

## Projects Covered

1. **Modular CLI Text Processor** – function-pointer command table
2. **Plugin-Based File Inspector** – magic-byte dispatch
3. **Stack-Based Virtual Machine** – opcode dispatch table
4. **Virtual File System / Device Driver** – `struct file_ops` of function pointers
5. **Custom Memory Allocator concepts** – pointer arithmetic foundations

## Repository Structure

```text
common/    vm.h, opcodes.h, image.h/.c   (shared by firmware + host format)
firmware/  main.c vm.c vfs.c hw_hal.c console.c loader.c   (portable, no MCU code)
port/      hw_port.h  port_sim.c  port_stm32f4.c           (the ONLY files you port)
host/      compiler.py (assembler -> .bin image)  upload.py (UART programmer)
tests/     run_tests.sh, stub/stm32f4xx.h
```

## Host simulation

```bash
make run     # assembles example.asm, uses it as the sim "flash", boots the VM
make test    # 14 regression checks (upload, CRC, VM safety, ...)
```

Expected output:

```text
--- Firmware Boot ---
Loaded 7 bytes from Flash.
Executing Bytecode...
Output: 15
VM Halted.
```

## Architecture

- `struct file_ops` (open/read/write/close) is unchanged; devices `flash` and `uart` register with the VFS.
- `hw_hal.c` builds those ops on six primitives from `port/hw_port.h`; this is the only interface a new MCU must implement.
- `opcode_table[256]` is the VM dispatch table (unchanged). VM errors (overflow, underflow, bad opcode, missing HALT) are reported, never UB.
- Program image: `"VMB1" | u16 len | u16 ver | u32 crc32 | bytecode`. The firmware validates magic and CRC before running.
- Output (`PRINT`, boot messages) goes through the VFS `uart` device, so it appears on the real serial port on hardware.

## Running on real hardware (STM32F4 reference port, included)

1. Wiring: USART2 PA2/PA3 (ST-LINK VCP), W25Qxx on SPI1 (PA5 SCK, PA6 MISO, PA7 MOSI, PA4 /CS). Assumes the default 16 MHz HSI clock; adjust `PORT_CPU_HZ` if you set up a PLL.
2. Build (needs `arm-none-eabi-gcc` + CMSIS/device headers, startup file, linker script from your STM32Cube package):
   ```bash
   make stm32 CMSIS_INC="-I<CMSIS>/Include -I<Device>/Include" DEFS=-DSTM32F446xx \
        STARTUP=startup_stm32f446xx.s LDSCRIPT=STM32F446RETx_FLASH.ld
   ```
   Flash `firmware.bin` with ST-LINK / `st-flash` / OpenOCD.
3. Compile a program on the host: `python3 host/compiler.py prog.asm prog.bin`
4. Reset the board and within the 1.5 s boot window run: `python3 host/upload.py prog.bin /dev/ttyACM0`
   (the loader CRC-checks, erases and programs the SPI flash). Alternatively, program `prog.bin` at flash offset 0 with an external programmer.
5. On every boot the MCU mounts the VFS, loads and verifies the image from flash, and runs the VM; output appears on the serial console.

Porting to another MCU: copy `port/port_stm32f4.c`, re-implement the same functions (`port_init`, `port_uart_read/write`, `port_flash_read/write/erase_sector`, `port_boot_window_ms`, `port_halt`) with that vendor's registers or HAL, and add it to the build. Nothing else changes.

`make check-stm32` syntax-checks the STM32 port on the host with a stub header. It has not been run on silicon, so verify the register setup against your board's reference manual.

## License

MIT – educational use encouraged.
