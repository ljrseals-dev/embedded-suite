#!/usr/bin/env python3
"""Bytecode assembler for the embedded VM.

    python3 compiler.py prog.asm [out.bin]      # image with header + CRC (default)
    python3 compiler.py prog.asm out.bin --raw  # bare bytecode, no header

Image format (little-endian): "VMB1" | u16 len | u16 version | u32 crc32 | payload
"""
import struct
import sys
import zlib

OPCODES = {"HALT": 0x00, "PUSH": 0x01, "ADD": 0x02, "PRINT": 0x03}
OPERANDS = {"PUSH": 1}          # operand byte counts
MAGIC, VERSION, MAX_PAYLOAD = b"VMB1", 1, 4096


def assemble(source: str) -> bytes:
    out = bytearray()
    for n, raw in enumerate(source.splitlines(), 1):
        line = raw.split("#", 1)[0].split(";", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        op = parts[0].upper()
        if op not in OPCODES:
            raise ValueError(f"Line {n}: unknown opcode '{parts[0]}'")
        want = OPERANDS.get(op, 0)
        if len(parts) - 1 != want:
            raise ValueError(f"Line {n}: {op} takes {want} operand(s), got {len(parts) - 1}")
        out.append(OPCODES[op])
        if want:
            try:
                val = int(parts[1], 0)
            except ValueError:
                raise ValueError(f"Line {n}: bad number '{parts[1]}'")
            if not 0 <= val <= 255:
                raise ValueError(f"Line {n}: PUSH argument must be 0-255")
            out.append(val)
    if len(out) > MAX_PAYLOAD:
        raise ValueError(f"program is {len(out)} bytes, max {MAX_PAYLOAD}")
    return bytes(out)


def make_image(payload: bytes) -> bytes:
    return MAGIC[:4] + struct.pack("<HHI", len(payload), VERSION, zlib.crc32(payload) & 0xFFFFFFFF) + payload


def main(argv):
    raw = "--raw" in argv
    args = [a for a in argv[1:] if a != "--raw"]
    if not args:
        print(__doc__)
        return 1
    src_path = args[0]
    source = sys.stdin.read() if src_path == "-" else open(src_path).read()
    out_path = args[1] if len(args) > 1 else ("out.bin" if src_path == "-" else src_path.rsplit(".", 1)[0] + ".bin")
    try:
        payload = assemble(source)
    except ValueError as e:
        print(f"Error: {e}", file=sys.stderr)
        return 1
    data = payload if raw else make_image(payload)
    with open(out_path, "wb") as f:
        f.write(data)
    print(f"Compiled {len(payload)} bytecode bytes -> {out_path} ({len(data)} bytes{', raw' if raw else ''})")
    print("Hex:", data.hex())
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
