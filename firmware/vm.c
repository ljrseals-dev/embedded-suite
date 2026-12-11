#include "vm.h"
#include "opcodes.h"
#include "console.h"
#include <limits.h>
#include <string.h>

static void op_halt(VM *vm) {
    vm->halted = 1;
    console_printf("VM Halted.\n");
}

static void op_push(VM *vm) {
    if (vm->pc >= vm->code_size) {
        vm->error = VM_ERR_TRUNCATED;
        return;
    }
    if (vm->sp >= STACK_SIZE) {
        vm->error = VM_ERR_STACK_OVERFLOW;
        return;
    }

    /* PUSH is an unsigned-byte immediate, zero-extended to int32_t. */
    vm->stack[vm->sp] = (int32_t)vm->code[vm->pc];
    vm->sp++;
    vm->pc++;
}

static void op_add(VM *vm) {
    int32_t lhs, rhs;
    int64_t sum;

    if (vm->sp < 2) {
        vm->error = VM_ERR_STACK_UNDERFLOW;
        return;
    }

    /* Validate before mutation: failed ADD preserves both operands and SP. */
    lhs = vm->stack[vm->sp - 2];
    rhs = vm->stack[vm->sp - 1];
    sum = (int64_t)lhs + (int64_t)rhs;
    if (sum < INT32_MIN || sum > INT32_MAX) {
        vm->error = VM_ERR_ARITH_OVERFLOW;
        return;
    }

    vm->stack[vm->sp - 2] = (int32_t)sum;
    vm->sp--;
}

static void op_print(VM *vm) {
    if (vm->sp < 1) {
        vm->error = VM_ERR_STACK_UNDERFLOW;
        return;
    }
    /* PRINT is observational and leaves the top stack cell in place. */
    console_printf("Output: %ld\n", (long)vm->stack[vm->sp - 1]);
}

OpcodeFn opcode_table[256] = {
    [OP_HALT]  = op_halt,
    [OP_PUSH]  = op_push,
    [OP_ADD]   = op_add,
    [OP_PRINT] = op_print
};

const char *vm_error_str(int err) {
    switch (err) {
    case VM_OK:                  return "ok";
    case VM_ERR_STACK_OVERFLOW:  return "stack overflow";
    case VM_ERR_STACK_UNDERFLOW: return "stack underflow";
    case VM_ERR_TRUNCATED:       return "truncated instruction";
    case VM_ERR_BAD_OPCODE:      return "unknown opcode";
    case VM_ERR_NO_HALT:         return "program ended without HALT";
    case VM_ERR_ARITH_OVERFLOW:  return "signed 32-bit arithmetic overflow";
    case VM_ERR_INVALID_ARGUMENT:return "invalid VM initialization arguments";
    case VM_ERR_INVALID_STATE:   return "invalid VM execution state";
    default:                     return "unknown VM error";
    }
}

void vm_init(VM *vm, const unsigned char *code, int size) {
    if (vm == NULL) return;
    memset(vm, 0, sizeof(*vm));
    if (size < 0 || (code == NULL && size != 0)) {
        vm->error = VM_ERR_INVALID_ARGUMENT;
        return;
    }
    vm->code = code;
    vm->code_size = (size_t)size;
}

void vm_run(VM *vm) {
    if (vm == NULL) return;
    if (vm->error != VM_OK) {
        console_printf("VM Error: %s\n", vm_error_str(vm->error));
        return;
    }
    if (vm->sp > STACK_SIZE || vm->pc > vm->code_size ||
        (vm->code == NULL && vm->code_size != 0)) {
        vm->error = VM_ERR_INVALID_STATE;
    }

    while (!vm->halted && vm->error == VM_OK && vm->pc < vm->code_size) {
        unsigned char instr = vm->code[vm->pc++];
        OpcodeFn fn = opcode_table[instr];
        if (fn != NULL) {
            fn(vm);
        } else {
            vm->error = VM_ERR_BAD_OPCODE;
            console_printf("Unknown Opcode: 0x%02X\n", instr);
        }
    }

    if (!vm->halted && vm->error == VM_OK) vm->error = VM_ERR_NO_HALT;
    if (vm->error != VM_OK) console_printf("VM Error: %s\n", vm_error_str(vm->error));
}
