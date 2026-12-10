#ifndef VM_H
#define VM_H

#define STACK_SIZE 256

typedef struct {
    int stack[STACK_SIZE];
    int sp; // Stack Pointer
    int pc; // Program Counter
    unsigned char *code;
    int code_size;
} VM;

// The Opcode Function Pointer type
typedef void (*OpcodeFn)(VM *);

// The Dispatch Table (Array of Function Pointers - Image 1, Line 4 style)
extern OpcodeFn opcode_table[256];

void vm_init(VM *vm, unsigned char *code, int size);
void vm_run(VM *vm);

#endif
