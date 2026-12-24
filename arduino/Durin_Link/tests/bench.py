"""Bridge the C++ host simulation through the real relay on three PTYs."""
import os
import pty
import select
import subprocess
import sys
from contextlib import ExitStack
from pathlib import Path

import serial

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import relay


def pair(stack):
    master, slave = pty.openpty()
    for fd in (master, slave):
        stack.callback(os.close, fd)
    port = serial.Serial(os.ttyname(slave), 115200, timeout=.1, write_timeout=.5)
    return master, stack.enter_context(port)


def read_exact(fd, length):
    result = b""
    while len(result) < length:
        if not select.select([fd], [], [], 2)[0]:
            raise TimeoutError("No relay output on virtual listener")
        block = os.read(fd, length-len(result))
        if not block:
            raise EOFError("Listener closed")
        result += block
    return result


def run(exe):
    with ExitStack() as stack:
        r4, source = pair(stack)
        mega, audio = pair(stack)
        lcd, panel = pair(stack)
        sinks = [("mega", audio), ("panel", panel)]
        proc = stack.enter_context(subprocess.Popen(
            [exe, "--ports"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0))
        stack.callback(proc.kill)
        count = 0
        events = []
        os.write(mega, b"Audio ready\n")
        os.write(lcd, b"Panel ready\n")
        while True:
            if not select.select([proc.stdout], [], [], 5)[0]:
                raise TimeoutError("Host simulation stalled")
            line = proc.stdout.readline()
            if not line:
                break
            if line.startswith(b"EVENT "):
                events.append(line.decode().strip())
                continue
            if not line.startswith(b"TX "):
                print(line.decode().strip())
                continue
            frame = bytes.fromhex(line[3:].decode())
            if len(frame) != 16:
                raise ValueError("Expected a 16-byte bench frame")
            # Vary USB fragment boundaries without advancing simulated time.
            split = count % 15 + 1
            for block in (frame[:split], frame[split:]):
                if os.write(r4, block) != len(block):
                    raise IOError("Short virtual source write")
                if not select.select([source], [], [], 2)[0]:
                    raise TimeoutError("No data on virtual source")
                relay.pump(source, sinks)
                while source.in_waiting:
                    relay.pump(source, sinks)
            proc.stdin.write(read_exact(mega, 16) + read_exact(lcd, 16))
            proc.stdin.flush()
            count += 1
        if proc.wait(timeout=2):
            raise RuntimeError("Host simulation failed")
        if count < 15:
            raise AssertionError("Did not exercise all 15 frame split positions")
        if select.select([r4], [], [], 0)[0]:
            raise AssertionError("Unexpected return data on the R4 port")
        print(f"PASS {count} frames through three virtual ports, no return traffic", flush=True)
        subprocess.run(["node", Path(__file__).with_name("lighting.cjs")],
                       input="\n".join(events), text=True, check=True)


if __name__ == "__main__":
    run(sys.argv[1])
