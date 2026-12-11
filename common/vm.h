#ifndef VM_H
#define VM_H

#include <stddef.h>
#include <stdint.h>

#define STACK_SIZE 256
#define VM_ABI_VERSION 1u

/*
 * VM v1 arithmetic and execution contract:
 * - Stack cells are exactly signed 32-bit integers.
 * - PUSH consumes one unsigned byte and zero-extends it to int32_t (0..255).
 * - ADD computes lhs + rhs with a wider intermediate; overflow is an error.
 * - ADD/stack failures do not mutate the operand stack.
 * - PRINT observes (does not pop) the top cell.
 * - A program is successful only after executing HALT.
 */
enum vm_error {
    VM_OK = 0,
    VM_ERR_STACK_OVERFLOW,
    VM_ERR_STACK_UNDERFLOW,
    VM_ERR_TRUNCATED,
    VM_ERR_BAD_OPCODE,
    VM_ERR_NO_HALT,
    VM_ERR_ARITH_OVERFLOW,
    VM_ERR_INVALID_ARGUMENT,
    VM_ERR_INVALID_STATE
};

typedef void (*VMPrintFn)(int32_t value, void *context);

typedef struct {
    int32_t stack[STACK_SIZE];
    uint32_t sp;
    uint32_t pc;
    int32_t halted;
    int32_t error;
} VMResult;

typedef struct {
    int32_t stack[STACK_SIZE];
    size_t sp;                 /* number of occupied cells: 0..STACK_SIZE */
    size_t pc;                 /* next byte to execute */
    const unsigned char *code;
    size_t code_size;
    int halted;
    enum vm_error error;
    VMPrintFn print_fn;        /* optional host callback for PRINT */
    void *print_context;
} VM;

typedef void (*OpcodeFn)(VM *);

/* Dispatch table: opcode byte -> handler */
extern OpcodeFn opcode_table[256];

/* Negative sizes and NULL code with nonzero size are rejected. */
void vm_init(VM *vm, const unsigned char *code, int size);
void vm_set_print_callback(VM *vm, VMPrintFn callback, void *context);
void vm_run(VM *vm);
const char *vm_error_str(int err);

/*
 * Stable C integration entry point. Returns a vm_error value and copies the
 * final machine state to result. PRINT events are delivered synchronously to
 * callback when non-NULL. The caller owns code and result storage.
 */
uint32_t vm_abi_version(void);
int32_t vm_execute(const unsigned char *code, int32_t size, VMPrintFn callback,
               void *context, VMResult *result);

#endif
