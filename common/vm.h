#ifndef VM_H
#define VM_H

#define STACK_SIZE 256

enum vm_error {
    VM_OK = 0,
    VM_ERR_STACK_OVERFLOW,
    VM_ERR_STACK_UNDERFLOW,
    VM_ERR_TRUNCATED,     /* PUSH with no argument byte */
    VM_ERR_BAD_OPCODE,
    VM_ERR_NO_HALT        /* ran off the end of the program */
};

typedef struct {
    int stack[STACK_SIZE];
    int sp;                 /* stack pointer */
    int pc;                 /* program counter */
    const unsigned char *code;
    int code_size;
    int halted;
    int error;              /* enum vm_error */
} VM;

typedef void (*OpcodeFn)(VM *);

/* Dispatch table: opcode byte -> handler */
extern OpcodeFn opcode_table[256];

void        vm_init(VM *vm, const unsigned char *code, int size);
void        vm_run(VM *vm);
const char *vm_error_str(int err);

#endif
