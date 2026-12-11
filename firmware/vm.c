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
    int32_t value;
    if (vm->sp < 1) {
        vm->error = VM_ERR_STACK_UNDERFLOW;
        return;
    }
    value = vm->stack[vm->sp - 1];
    if (vm->print_fn != NULL) {
        vm->print_fn(value, vm->print_context);
    } else {
        console_printf("Output: %ld\n", (long)value);
    }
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

void vm_set_print_callback(VM *vm, VMPrintFn callback, void *context) {
    if (vm == NULL) return;
    vm->print_fn = callback;
    vm->print_context = context;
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

uint32_t vm_abi_version(void) {
    return VM_ABI_VERSION;
}

int32_t vm_execute(const unsigned char *code, int32_t size, VMPrintFn callback,
               void *context, VMResult *result) {
    VM vm;
    if (result == NULL) return VM_ERR_INVALID_ARGUMENT;
    memset(result, 0, sizeof(*result));
    vm_init(&vm, code, size);
    vm_set_print_callback(&vm, callback, context);
    vm_run(&vm);
    result->sp = (uint32_t)vm.sp;
    result->pc = (uint32_t)vm.pc;
    result->halted = (int32_t)vm.halted;
    result->error = (int32_t)vm.error;
    if (vm.sp <= STACK_SIZE) {
        memcpy(result->stack, vm.stack, vm.sp * sizeof(vm.stack[0]));
    }
    return (int32_t)vm.error;
}
