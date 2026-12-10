#!/usr/bin/env python3
"""
Simple bytecode compiler for the embedded VM.
Reads a text-based assembly-like language and outputs binary bytecode.

Example input:
    PUSH 5
    PUSH 10
    ADD
    PRINT
    HALT
"""

import sys
import struct

OPCODES = {
    "HALT": 0x00,
    "PUSH": 0x01,
    "ADD":  0x02,
    "PRINT": 0x03,
}

def compile_source(source: str) -> bytes:
    bytecode = bytearray()
    for line_num, line in enumerate(source.strip().splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#") or line.startswith(";"):
            continue
        parts = line.split()
        op = parts[0].upper()
        if op not in OPCODES:
            raise ValueError(f"Line {line_num}: Unknown opcode '{op}'")
        bytecode.append(OPCODES[op])
        if op == "PUSH":
            if len(parts) < 2:
                raise ValueError(f"Line {line_num}: PUSH requires an argument")
            try:
                val = int(parts[1])
                if not (0 <= val <= 255):
                    raise ValueError("PUSH argument must be 0-255")
                bytecode.append(val)
            except ValueError as e:
                raise ValueError(f"Line {line_num}: {e}")
    return bytes(bytecode)

def main():
    if len(sys.argv) < 2:
        print("Usage: python compiler.py <input.asm> [output.bin]")
        print("  or:  echo 'PUSH 5\\nADD' | python compiler.py -")
        sys.exit(1)

    if sys.argv[1] == "-":
        source = sys.stdin.read()
        out_path = sys.argv[2] if len(sys.argv) > 2 else "out.bin"
    else:
        with open(sys.argv[1], "r") as f:
            source = f.read()
        out_path = sys.argv[2] if len(sys.argv) > 2 else sys.argv[1].rsplit(".", 1)[0] + ".bin"

    try:
        bytecode = compile_source(source)
        with open(out_path, "wb") as f:
            f.write(bytecode)
        print(f"Compiled {len(bytecode)} bytes -> {out_path}")
        print("Hex dump:", bytecode.hex())
    except ValueError as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()
