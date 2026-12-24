"""One-way USB bench relay. Never forward listener data to the R4."""
import argparse
import binascii
import struct
from contextlib import ExitStack
import os
import time
import serial


def pump(source, sinks):
    # Bound backlog after a host pause. Both parsers resync on a full frame.
    if source.in_waiting > 64:
        source.reset_input_buffer()
    data = source.read(min(64, source.in_waiting or 1))
    forward(data, sinks)


def forward(data, sinks):
    for name, port in sinks:
        if data and port.write(data) != len(data):
            raise IOError(f"short write to {name}")
        if port.in_waiting:
            print(name, port.read(min(port.in_waiting, 256)).decode("ascii", "replace").strip())


def demo_frame(sequence, state):
    payload = struct.pack(">2sBBHBHHBBB", b"DR", 1, 1, sequence, state,
                          65535, 65535, 0, 0, 0)
    return payload + struct.pack(">H", binascii.crc_hqx(payload, 0xffff))


def demo(sinks):
    # One pass, no motion commands and no fabricated angles.
    seq = 0
    for label, state, count in (("Idle", 1, 15), ("Opening", 2, 30),
                                ("STOP", 6, 15), ("Unknown", 0, 10),
                                ("Closing", 3, 30), ("Link lost", None, 12),
                                ("Closing", 3, 10), ("Idle", 1, 10)):
        print("Demo", label)
        for _ in range(count):
            frame = demo_frame(seq, state) if state is not None else b""
            forward(frame, sinks)
            seq += 1
            time.sleep(.1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--r4")
    mode.add_argument("--demo", action="store_true")
    for role in ("mega", "panel"):
        parser.add_argument("--"+role, required=True)
    paths = vars(parser.parse_args())
    devices = [paths[k] for k in ("r4", "mega", "panel") if paths[k]]
    if len(set(os.path.realpath(p) for p in devices)) != len(devices):
        parser.error("Select distinct bench devices")
    with ExitStack() as stack:
        def connect(role):
            return stack.enter_context(serial.Serial(paths[role], 115200, timeout=.02,
                                                     write_timeout=.02))
        sinks = [(role, connect(role)) for role in ("mega", "panel")]
        if paths["demo"]:
            time.sleep(3)
            demo(sinks)
            return
        source = connect("r4")
        time.sleep(2)
        source.reset_input_buffer()
        while True:
            pump(source, sinks)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
