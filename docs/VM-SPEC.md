# Embedded Suite VM — Version 1 Contract

This document defines the bytecode execution contract implemented by
`common/vm.h` and `firmware/vm.c`. The VM is a deterministic, bounded,
stack-based interpreter.

## Machine model

- Stack capacity: exactly 256 cells.
- Stack cell: signed 32-bit integer (`int32_t`).
- Stack pointer (`sp`): number of occupied cells, in the inclusive range
  0 through 256.
- Program counter (`pc`): byte offset of the next instruction or operand.
- Code: immutable byte sequence supplied by the caller.
- A program succeeds only by executing `HALT`.

## Instruction encoding

| Opcode | Mnemonic | Encoding | Semantics |
|---|---|---|---|
| `0x00` | HALT | one byte | Halt successfully. |
| `0x01` | PUSH | opcode, one byte | Push the unsigned immediate, zero-extended to int32 (0–255). |
| `0x02` | ADD | one byte | Replace the top two cells with their signed 32-bit sum. |
| `0x03` | PRINT | one byte | Print the top cell without removing it. |

All other opcode bytes are invalid in v1. There are no implicit operands,
signed immediates, branches, or implicit stack conversions.

## Arithmetic

ADD evaluates its operands as signed 32-bit integers. The implementation
uses a signed 64-bit intermediate to detect whether the mathematical result
is outside [INT32_MIN, INT32_MAX]. Overflow raises
`VM_ERR_ARITH_OVERFLOW`; the stack pointer and both operand cells remain
unchanged. Arithmetic never wraps, saturates, or relies on C signed overflow.

## Stack and failure atomicity

- PUSH on a full stack raises `VM_ERR_STACK_OVERFLOW`.
- PUSH without its immediate byte raises `VM_ERR_TRUNCATED`.
- ADD with fewer than two cells raises `VM_ERR_STACK_UNDERFLOW`.
- PRINT with an empty stack raises `VM_ERR_STACK_UNDERFLOW`.
- Failed PUSH/ADD operations do not mutate the stack.
- PRINT is observational and does not pop.
- Stack pointer values above capacity are invalid VM state.

## Program termination and validation

- Reaching the end of code without HALT raises `VM_ERR_NO_HALT`.
- An unassigned opcode raises `VM_ERR_BAD_OPCODE`.
- Negative code length, or a null code pointer with nonzero length, raises
  `VM_ERR_INVALID_ARGUMENT`.
- A program counter beyond the code length, an oversized stack pointer, or
  inconsistent null code state raises `VM_ERR_INVALID_STATE`.
- Empty code is a valid input buffer but fails execution with
  `VM_ERR_NO_HALT`.
- VM errors are terminal for that execution; callers must reinitialize the VM
  before running another program.

## Compatibility

The existing `VMB1` image header and opcode byte values are unchanged.
PUSH remains an unsigned one-byte immediate. Existing assembler-generated
programs therefore retain their encoding and expected results. This contract
does not claim that the STM32 port has been run on physical hardware.
