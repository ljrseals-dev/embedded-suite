#include <stdio.h>
#include <string.h>
#include "../common/vm.h"
#include "../common/opcodes.h"
#include "hw_hal.h"
#include "vfs.h"

// --- Opcode Implementations ---
void op_halt(VM *vm) {
    (void)vm;
    printf("VM Halted.\n");
}

void op_push(VM *vm) {
    if (vm->pc < vm->code_size) {
        vm->stack[vm->sp++] = vm->code[vm->pc++]; // Read next byte as argument
    }
}

void op_add(VM *vm) {
    if (vm->sp >= 2) {
        int b = vm->stack[--vm->sp];
        int a = vm->stack[--vm->sp];
        vm->stack[vm->sp++] = a + b;
    }
}

void op_print(VM *vm) {
    if (vm->sp > 0) {
        printf("Output: %d\n", vm->stack[vm->sp - 1]);
    }
}

// The Dispatch Table (Image 1, Line 4 concept)
// Maps opcode bytes directly to functions
OpcodeFn opcode_table[256] = {
    [OP_HALT]  = op_halt,
    [OP_PUSH]  = op_push,
    [OP_ADD]   = op_add,
    [OP_PRINT] = op_print
};

void vm_init(VM *vm, unsigned char *code, int size) {
    memset(vm, 0, sizeof(VM));
    vm->sp = 0;
    vm->pc = 0;
    vm->code = code;
    vm->code_size = size;
}

void vm_run(VM *vm) {
    // The execution loop (Image 2, Line 21 style: while((c = getc(f)) > 0))
    while (vm->pc < vm->code_size) {
        unsigned char instruction = vm->code[vm->pc++];
        
        OpcodeFn func = opcode_table[instruction];
        if (func != NULL) {
            func(vm);
            if (instruction == OP_HALT) {
                break;
            }
        } else {
            printf("Unknown Opcode: 0x%02X\n", instruction);
            break;
        }
    }
}

// --- Firmware Entry Point ---
int main(void) {
    printf("--- Firmware Boot ---\n");
    
    // 1. Initialize Hardware (Mounts VFS)
    hw_init();

    // 2. Open the "flash" device to read our program
    int fd = vfs_open("flash");
    if (fd < 0) {
        printf("Failed to open flash!\n");
        return -1;
    }

    // 3. Read the bytecode into memory
    unsigned char bytecode[1024];
    int bytes_read = vfs_read(fd, (char*)bytecode, sizeof(bytecode));
    printf("Loaded %d bytes from Flash.\n", bytes_read);

    vfs_close(fd);

    // 4. Initialize and run the VM
    VM my_vm;
    vm_init(&my_vm, bytecode, bytes_read);
    printf("Executing Bytecode...\n");
    vm_run(&my_vm);

    return 0;
}
