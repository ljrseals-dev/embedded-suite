#include "vm.h"
#include "opcodes.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int failures;
static int checks;

#define CHECK(expr) do { \
    checks++; \
    if (!(expr)) { \
        failures++; \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    } \
} while (0)

static void test_push_and_add(void) {
    const unsigned char code[] = { OP_PUSH, 1, OP_PUSH, 2, OP_ADD, OP_HALT };
    VM vm;
    vm_init(&vm, code, (int)sizeof(code));
    vm_run(&vm);
    CHECK(vm.error == VM_OK);
    CHECK(vm.halted != 0);
    CHECK(vm.sp == 1);
    CHECK(vm.stack[0] == 3);
    CHECK(vm.pc == sizeof(code));
}

static void test_push_zero_extends_unsigned_byte(void) {
    const unsigned char code[] = { OP_PUSH, 0xff, OP_HALT };
    VM vm;
    vm_init(&vm, code, (int)sizeof(code));
    vm_run(&vm);
    CHECK(vm.error == VM_OK);
    CHECK(vm.sp == 1);
    CHECK(vm.stack[0] == 255);
}

static void test_stack_boundaries(void) {
    unsigned char code[STACK_SIZE * 2 + 3];
    VM vm;
    size_t i;
    for (i = 0; i < STACK_SIZE; ++i) {
        code[i * 2] = OP_PUSH;
        code[i * 2 + 1] = (unsigned char)i;
    }
    code[STACK_SIZE * 2] = OP_HALT;
    vm_init(&vm, code, (int)(STACK_SIZE * 2 + 1));
    vm_run(&vm);
    CHECK(vm.error == VM_OK);
    CHECK(vm.sp == STACK_SIZE);
    CHECK(vm.stack[0] == 0);
    CHECK(vm.stack[STACK_SIZE - 1] == 255);

    code[STACK_SIZE * 2] = OP_PUSH;
    code[STACK_SIZE * 2 + 1] = 7;
    code[STACK_SIZE * 2 + 2] = OP_HALT;
    vm_init(&vm, code, (int)sizeof(code));
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_STACK_OVERFLOW);
    CHECK(vm.sp == STACK_SIZE);
}

static void test_underflow_preserves_stack(void) {
    const unsigned char add[] = { OP_ADD, OP_HALT };
    const unsigned char print[] = { OP_PRINT, OP_HALT };
    VM vm;

    vm_init(&vm, add, (int)sizeof(add));
    vm.stack[0] = 42;
    vm.sp = 1;
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_STACK_UNDERFLOW);
    CHECK(vm.sp == 1 && vm.stack[0] == 42);

    vm_init(&vm, print, (int)sizeof(print));
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_STACK_UNDERFLOW);
    CHECK(vm.sp == 0);
}

static void test_add_overflow_is_atomic(void) {
    const unsigned char code[] = { OP_ADD, OP_HALT };
    VM vm;
    vm_init(&vm, code, (int)sizeof(code));
    vm.stack[0] = INT32_MAX;
    vm.stack[1] = 1;
    vm.sp = 2;
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_ARITH_OVERFLOW);
    CHECK(vm.sp == 2);
    CHECK(vm.stack[0] == INT32_MAX && vm.stack[1] == 1);
}

static void test_add_signed_values(void) {
    const unsigned char code[] = { OP_ADD, OP_HALT };
    VM vm;
    vm_init(&vm, code, (int)sizeof(code));
    vm.stack[0] = -9;
    vm.stack[1] = 4;
    vm.sp = 2;
    vm_run(&vm);
    CHECK(vm.error == VM_OK);
    CHECK(vm.sp == 1 && vm.stack[0] == -5);
}

static void test_malformed_programs(void) {
    const unsigned char truncated[] = { OP_PUSH };
    const unsigned char no_halt[] = { OP_PUSH, 1 };
    const unsigned char empty[] = { 0 };
    VM vm;
    unsigned int opcode;

    vm_init(&vm, truncated, (int)sizeof(truncated));
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_TRUNCATED);
    CHECK(vm.sp == 0);

    vm_init(&vm, no_halt, 2);
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_NO_HALT);
    CHECK(vm.sp == 1 && vm.stack[0] == 1);

    vm_init(&vm, empty, 0);
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_NO_HALT);

    /* Every currently unassigned opcode byte must be rejected. */
    for (opcode = 4; opcode <= 255; ++opcode) {
        unsigned char bad = (unsigned char)opcode;
        vm_init(&vm, &bad, 1);
        vm_run(&vm);
        CHECK(vm.error == VM_ERR_BAD_OPCODE);
    }
}

static void test_invalid_initialization_and_state(void) {
    const unsigned char halt[] = { OP_HALT };
    VM vm;
    vm_init(&vm, halt, -1);
    CHECK(vm.error == VM_ERR_INVALID_ARGUMENT);
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_INVALID_ARGUMENT);

    vm_init(&vm, NULL, 1);
    CHECK(vm.error == VM_ERR_INVALID_ARGUMENT);

    vm_init(&vm, halt, (int)sizeof(halt));
    vm.pc = vm.code_size + 1;
    vm_run(&vm);
    CHECK(vm.error == VM_ERR_INVALID_STATE);
}


static void capture_print(int32_t value, void *context) {
    *(int32_t *)context = value;
}

static void test_print_callback_and_c_api(void) {
    CHECK(vm_abi_version() == VM_ABI_VERSION);
    const unsigned char code[] = {
        OP_PUSH, 7, OP_PUSH, 8, OP_ADD, OP_PRINT, OP_HALT
    };
    VM vm;
    VMResult result;
    int32_t printed = 0;
    int status;

    vm_init(&vm, code, (int)sizeof(code));
    vm_set_print_callback(&vm, capture_print, &printed);
    vm_run(&vm);
    CHECK(vm.error == VM_OK);
    CHECK(printed == 15);
    CHECK(vm.sp == 1 && vm.stack[0] == 15);

    printed = 0;
    status = vm_execute(code, (int)sizeof(code), capture_print, &printed, &result);
    CHECK(status == VM_OK);
    CHECK(result.error == VM_OK && result.halted);
    CHECK(result.sp == 1 && result.stack[0] == 15);
    CHECK(printed == 15);
    CHECK(vm_execute(code, (int)sizeof(code), NULL, NULL, NULL) == VM_ERR_INVALID_ARGUMENT);
}

int main(void) {
    test_push_and_add();
    test_push_zero_extends_unsigned_byte();
    test_stack_boundaries();
    test_underflow_preserves_stack();
    test_add_overflow_is_atomic();
    test_add_signed_values();
    test_malformed_programs();
    test_invalid_initialization_and_state();
    test_print_callback_and_c_api();
    printf("%s: %d checks, %d failures\n",
           failures == 0 ? "PASS" : "FAIL", checks, failures);
    return failures == 0 ? 0 : 1;
}
