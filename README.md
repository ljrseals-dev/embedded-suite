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
embedded_suite/
├── Makefile
├── README.md
├── common/
│   ├── vm.h
│   └── opcodes.h
├── firmware/
│   ├── main.c          # VM + entry point
│   ├── hw_hal.c        # Mock Flash & UART hardware
│   ├── hw_hal.h
│   ├── vfs.c           # Virtual File System
│   └── vfs.h
└── host/
    └── compiler.py     # Simple bytecode assembler
```

## Quick Start (Host Simulation)

```bash
# Build the firmware simulation
make

# Run it
./firmware_sim
```

Expected output:

```text
--- Firmware Boot ---
Loaded 6 bytes from Flash.
Executing Bytecode...
Output: 15
VM Halted.
```

## How It Works

### VFS (Image 1 – Function Pointer Struct)

`struct file_ops` holds function pointers for `open` / `read` / `write` / `close`.  
Devices (mock SPI Flash, UART) register themselves. User code talks only to the VFS API.

### Virtual Machine (Image 1 + Image 2)

- An array of function pointers (`OpcodeFn opcode_table[256]`) acts as the dispatch table.
- Bytecode is read from the “flash” device exactly like the classic `while ((c = getc(f)) ...)` loop.
- Opcodes: `PUSH`, `ADD`, `PRINT`, `HALT`.

### Bridging to Real Firmware

Replace the bodies of the functions in `hw_hal.c` with real HAL calls:

- SPI Flash → `HAL_SPI_Receive` / flash driver
- UART → `HAL_UART_Receive`

The VFS, VM, and application logic stay identical.

## Host Tool: Bytecode Compiler

```bash
# Example assembly
cat > example.asm << 'EOF'
PUSH 5
PUSH 10
ADD
PRINT
HALT
EOF

python3 host/compiler.py example.asm
# → example.bin
```

You can then load the generated binary into the mock flash (or transfer it over UART on real hardware).

## Next Steps for Real Hardware

1. Port `hw_hal.c` to your MCU’s HAL / register-level drivers.
2. Keep the exact same `struct file_ops` and opcode table.
3. Use the Python compiler on the host to generate bytecode.
4. Transfer the `.bin` via UART, USB, or external flash programmer.
5. The MCU boots, mounts the VFS, loads bytecode, and runs the VM.

## License

MIT – educational use encouraged.
