"""Exercise real pyserial reads and writes over three Unix pseudo-terminals."""
import os
import pty
from contextlib import ExitStack
from pathlib import Path
import sys
import serial
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import relay

with ExitStack() as stack:
    def pair():
        master, slave = pty.openpty()
        for fd in (master, slave):
            stack.callback(os.close, fd)
        os.set_blocking(master, False)
        return master, stack.enter_context(serial.Serial(os.ttyname(slave), 115200, timeout=.05))

    r4, source = pair()
    mega, listener = pair()
    s3, panel = pair()
    data = relay.demo_frame(100, 2) + relay.demo_frame(101, 6)
    os.write(r4, data)
    os.write(s3, b"Opening\n")
    os.write(mega, b"Audio ready\n")
    for _ in range(3):
        relay.pump(source, [("mega", listener), ("panel", panel)])
    for fd in (mega,s3):
        assert os.read(fd, 256)==data
    try:
        os.read(r4, 256)
    except BlockingIOError:
        pass
    else:
        raise AssertionError("relay sent data to controller")
    print("PASS three virtual USB serial ports")
