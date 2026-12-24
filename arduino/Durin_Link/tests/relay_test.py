import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from relay import pump


class Port:
    def __init__(self, data):
        self.data = data
        self.output = b""

    @property
    def in_waiting(self):
        return len(self.data)

    def reset_input_buffer(self):
        self.data = b""

    def read(self, n):
        result, self.data = self.data[:n], self.data[n:]
        return result

    def write(self, data):
        self.output += data
        return len(data)


source, panel, mega = Port(b""), Port(b"Opening"), Port(b"Audio ready")
ports = [("panel", panel), ("mega", mega)]
for block in (bytes(range(65)), bytes(range(5)), bytes(range(5, 32))):
    source.data = block
    pump(source, ports)
assert panel.output == mega.output == bytes(range(32))
assert source.output == b""
print("PASS one-way USB relay, fragments and backlog")

import relay
relay.time.sleep = lambda _: None
panel.output = mega.output = b""
relay.demo(ports)
assert panel.output == mega.output and len(panel.output) == 120 * 16
Path(sys.argv[1]).write_bytes(panel.output)
