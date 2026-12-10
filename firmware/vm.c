#include "vm.h"
#include "opcodes.h"
#include "console.h"
#include <string.h>
#include <stddef.h>

static void op_halt(VM *vm) {
    vm->halted = 1;
    console_printf("VM Halted.\n");
}

static void op_push(VM *vm) {
    if (vm->pc >= vm->code_size) { vm->error = VM_ERR_TRUNCATED; return; }
    if (vm->sp >= STACK_SIZE)    { vm->error = VM_ERR_STACK_OVERFLOW; return; }
    vm->stack[vm->sp++] = vm->code[vm->pc++];
}

static void op_add(VM *vm) {
    if (vm->sp < 2) { vm->error = VM_ERR_STACK_UNDERFLOW; return; }
    int b = vm->stack[--vm->sp];
    int a = vm->stack[--vm->sp];
    vm->stack[vm->sp++] = (int)((unsigned)a + (unsigned)b);   /* defined wraparound */
}

static void op_print(VM *vm) {
    if (vm->sp < 1) { vm->error = VM_ERR_STACK_UNDERFLOW; return; }
    console_printf("Output: %d\n", vm->stack[vm->sp - 1]);
}

OpcodeFn opcode_table[256] = {
    [OP_HALT]  = op_halt,
    [OP_PUSH]  = op_push,
    [OP_ADD]   = op_add,
    [OP_PRINT] = op_print
};

const char *vm_error_str(int err) {
    switch (err) {
    case VM_OK:                 return "ok";
    case VM_ERR_STACK_OVERFLOW: return "stack overflow";
    case VM_ERR_STACK_UNDERFLOW:return "stack underflow";
    case VM_ERR_TRUNCATED:      return "truncated instruction";
    case VM_ERR_BAD_OPCODE:     return "unknown opcode";
    case VM_ERR_NO_HALT:        return "program ended without HALT";
    default:                    return "?";
    }
}

void vm_init(VM *vm, const unsigned char *code, int size) {
    memset(vm, 0, sizeof(VM));
    vm->code = code;
    vm->code_size = size;
}

void vm_run(VM *vm) {
    while (!vm->halted && vm->error == VM_OK && vm->pc < vm->code_size) {
        unsigned char instr = vm->code[vm->pc++];
        OpcodeFn fn = opcode_table[instr];
        if (fn) fn(vm);
        else { vm->error = VM_ERR_BAD_OPCODE;
               console_printf("Unknown Opcode: 0x%02X\n", instr); }
    }
    if (!vm->halted && vm->error == VM_OK) vm->error = VM_ERR_NO_HALT;
    if (vm->error != VM_OK) console_printf("VM Error: %s\n", vm_error_str(vm->error));
}
