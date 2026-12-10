#!/bin/sh
# Host-simulation regression tests. Run from repo root via `make test`.
set -u
SIM=./firmware_sim; C="python3 host/compiler.py"; fail=0
export SIM_FLASH=tests/flash.tmp
check() { # name, haystack, needle
  case "$2" in *"$3"*) echo "PASS $1";; *) echo "FAIL $1 (wanted '$3')"; echo "$2"; fail=1;; esac; }

rm -f $SIM_FLASH
out=$($SIM 2>&1); check "empty flash rejected" "$out" "No valid program"

printf 'PUSH 5\nPUSH 10\nADD\nPRINT\nHALT\n' | $C - tests/a.tmp >/dev/null
cp tests/a.tmp $SIM_FLASH
out=$($SIM); check "runs example" "$out" "Output: 15"; check "halts" "$out" "VM Halted."
check "loads 7 bytes (not 1024)" "$out" "Loaded 7 bytes"

printf 'PUSH 100\nPUSH 23\nADD\nPRINT\nHALT\n' | $C - tests/b.tmp >/dev/null
out=$( (printf U; cat tests/b.tmp) | SIM_BOOT_WINDOW_MS=500 $SIM )
check "UART upload acked" "$out" "AK"; check "upload runs new program" "$out" "Output: 123"
out=$($SIM); check "new program persisted in flash" "$out" "Output: 123"

# corrupt CRC must be rejected and the old image kept
python3 - <<'PY'
d=bytearray(open('tests/b.tmp','rb').read()); d[-1]^=0xFF; open('tests/bad.tmp','wb').write(d)
PY
out=$( (printf U; cat tests/bad.tmp) | SIM_BOOT_WINDOW_MS=500 $SIM ); check "bad CRC rejected" "$out" "E3"
out=$($SIM); check "old image intact after bad upload" "$out" "Output: 123"

# VM safety (raw programs, wrapped by compiler)
printf 'ADD\nHALT\n' | $C - tests/u.tmp >/dev/null; cp tests/u.tmp $SIM_FLASH
out=$($SIM); check "stack underflow caught" "$out" "stack underflow"
python3 - <<'PY'
import sys; sys.path.insert(0,'host'); import compiler as c
open('tests/o.tmp','wb').write(c.make_image(bytes([1,1]*300+[0])))
open('tests/n.tmp','wb').write(c.make_image(bytes([1,1])))
open('tests/x.tmp','wb').write(c.make_image(bytes([0x7F])))
PY
cp tests/o.tmp $SIM_FLASH; out=$($SIM); check "stack overflow caught" "$out" "stack overflow"
cp tests/n.tmp $SIM_FLASH; out=$($SIM); check "missing HALT caught" "$out" "without HALT"
cp tests/x.tmp $SIM_FLASH; out=$($SIM); check "bad opcode caught" "$out" "Unknown Opcode: 0x7F"

# assembler errors
printf 'PUSH 300\n' | $C - tests/z.tmp >/dev/null 2>&1 && { echo "FAIL range check"; fail=1; } || echo "PASS assembler range check"

rm -f tests/*.tmp
[ $fail -eq 0 ] && echo "ALL TESTS PASSED" || { echo "SOME TESTS FAILED"; exit 1; }
