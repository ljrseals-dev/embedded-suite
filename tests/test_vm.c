#include "vm.h"
#include "opcodes.h"
#include <limits.h>
#include <stdio.h>

static int failures;
static int checks;
#define CHECK(expr) do { checks++; if (!(expr)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); } } while (0)

static void test_print(void) {
    const unsigned char code[] = { OP_PUSH, 42, OP_PRINT, OP_HALT };
    VM vm;
    int32_t observed = 0;
    void capture(int32_t value, void *context) {
        *(int32_t *)context = value;
    }
    vm_init(&vm, code, (int)sizeof(code));
    vm_set_print_callback(&vm, capture, &observed);
    vm_run(&vm);
    CHECK(vm.error == VM_OK);
    CHECK(observed == 42);
    CHECK(vm.sp == 1 && vm.stack[0] == 42);
}

static void test_c_api(void) {
    const unsigned char code[] = { OP_PUSH, 7, OP_PUSH, 8, OP_ADD, OP_PRINT, OP_HALT };
    VMResult result;
    int32_t printed = 0;
    int status = vm_execute(code, (int)sizeof(code),
        (VMPrintFn)NULL, NULL, &result);
    CHECK(status == VM_OK);
    CHECK(result.error == VM_OK && result.halted);
    CHECK(result.sp == 1 && result.stack[0] == 15);
    CHECK(vm_execute(code, (int)sizeof(code), NULL, NULL, NULL) == VM_ERR_INVALID_ARGUMENT);
    (void)printed;
}

static void test_core(void) {
    const unsigned char code[] = { OP_PUSH, 1, OP_PUSH, 2, OP_ADD, OP_HALT };
    VM vm;
    vm_init(&vm, code, (int)sizeof(code));
    vm_run(&vm);
    CHECK(vm.error == VM_OK && vm.halted);
    CHECK(vm.sp == 1 && vm.stack[0] == 3);
}

int main(void) {
    test_core();
    test_print();
    test_c_api();
    printf("%s: %d checks, %d failures\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
