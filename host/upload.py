#!/usr/bin/env python3
"""Send a compiled image to the MCU bootloader window over a serial port.

    python3 upload.py prog.bin /dev/ttyACM0 [baud]      (needs: pip install pyserial)

Power-cycle / reset the board, then run this within the boot window
(1.5 s by default). Protocol: send 'U' -> expect 'A' -> send image -> 'K' = ok.
"""
import sys
import time

try:
    import serial
except ImportError:
    sys.exit("pyserial required: pip install pyserial")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    image = open(sys.argv[1], "rb").read()
    baud = int(sys.argv[3]) if len(sys.argv) > 3 else 115200
    with serial.Serial(sys.argv[2], baud, timeout=0.2) as s:
        deadline = time.time() + 10
        while time.time() < deadline:          # keep poking until the boot window catches 'U'
            s.write(b"U")
            if s.read(1) == b"A":
                break
        else:
            sys.exit("no ACK from target (reset the board and retry)")
        s.write(image)
        s.timeout = 5
        r = s.read(1)
        if r == b"K":
            print("Programmed OK")
            print(s.read(512).decode(errors="replace"), end="")
        else:
            sys.exit(f"upload failed: {r + s.read(1)!r}")


if __name__ == "__main__":
    main()
