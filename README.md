# Embedded Suite – Systems Programming Foundations

This monorepo demonstrates core C systems programming concepts:

- **Complex pointer declarations & function-pointer dispatch tables**
- **Low-level file I/O and CLI argument handling**
- **Stack-based Virtual Machine** with explicit, portable execution semantics
- **Virtual File System / Device Driver** using `struct file_ops`
- **Custom memory allocator concepts** and pointer arithmetic foundations

It combines them into a working VFS + stack-based VM that runs as a firmware
simulation on a host PC. The same architecture can be adapted to bare-metal
microcontrollers (STM32, ESP32, etc.).

## Projects covered

1. Modular CLI Text Processor – function-pointer command table
2. Plugin-Based File Inspector – magic-byte dispatch
3. Stack-Based Virtual Machine – opcode dispatch table
4. Virtual File System / Device Driver – `struct file_ops`
5. Custom Memory Allocator concepts

## Repository structure

```text
common/    vm.h, opcodes.h, image.h/.c
firmware/  main.c vm.c vfs.c hw_hal.c console.c loader.c
port/      hw_port.h port_sim.c port_stm32f4.c
host/      compiler.py (assembler -> .bin image) upload.py (UART programmer)
tests/     run_tests.sh, test_vm.c, target stubs
docs/      VM-SPEC.md
```

## Host simulation

```sh
make run     # assembles example.asm, uses it as simulated flash, boots the VM
make test    # direct VM unit tests + host simulator regression tests
make check-stm32  # syntax-check the STM32 port against the supplied stub
```

Expected example output:

```text
--- Firmware Boot ---
Loaded 7 bytes from Flash.
Executing Bytecode...
Output: 15
VM Halted.
```

## VM v1 contract

The VM uses 256 signed 32-bit stack cells. `PUSH` consumes one unsigned byte
and zero-extends it. `ADD` performs checked signed 32-bit addition; overflow
is an explicit VM error and does not mutate the stack. `PRINT` observes the
top cell without popping it. Unknown opcodes, truncated operands, stack
underflow/overflow, invalid VM state, and missing `HALT` are errors.

The complete instruction and failure contract is in
[`docs/VM-SPEC.md`](docs/VM-SPEC.md). The existing opcode values and VMB1
image format are preserved.

## Architecture

- `struct file_ops` (open/read/write/close) is unchanged; devices `flash` and
  `uart` register with the VFS.
- `hw_hal.c` builds those ops on primitives from `port/hw_port.h`.
- `opcode_table[256]` dispatches VM instructions.
- Program image: `"VMB1" | u16 len | u16 ver | u32 crc32 | bytecode`.
- Firmware validates image magic and CRC before executing bytecode.
- Output goes through the VFS `uart` device.

## STM32F4 reference port

The register-level STM32F4 port is included. A real target build requires
`arm-none-eabi-gcc`, CMSIS/device headers, a startup file, and a linker script.
See the Makefile for the invocation. `make check-stm32` performs a host-side
syntax check using a stub header; it does not establish physical-board
qualification. Verify register setup against the target board's reference
manual before hardware use.

## Verification boundaries

Host tests and CI qualify the portable VM and simulator paths only. They do
not prove correct behavior on physical STM32 hardware, nor do they constitute
a security certification or production-readiness claim.

## License

MIT – educational use encouraged.
