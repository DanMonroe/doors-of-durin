#include "../src/console.h"
#include <cassert>
using namespace console;
int main() {
  assert(checksum(reinterpret_cast<const uint8_t*>("123456789"), 9) == 0x29b1);
  Publisher tx;
  Display screen;
  Parser rx;
  Frame f{};
  Snapshot s{opening, 451, 221};
  Message m;
  assert(!screen.online(0));
  assert(tx.poll(s, 0, f) && !tx.poll(s, 99, f));
  assert(tx.poll(s, 100, f));
  for (int i = 0; i < 16; ++i) {
    Frame broken = f;
    broken.bytes[i] ^= 1;
    assert(!decode(broken, m));
  }
  for (int i = 0; i < 9; ++i) assert(!rx.feed(f.bytes[i], m));
  assert(!rx.feed(0xab, m));
  int delivered = 0;
  for (auto b : f.bytes) if (rx.feed(b, m)) ++delivered;
  assert(delivered == 1 && m.sequence == 1 && m.data.left == 451 && m.data.right == 221);
  assert(screen.receive(m, 100));
  assert(!screen.receive(m, 400));
  m.sequence = 0;
  assert(!screen.receive(m, 450));
  assert(screen.online(599) && !screen.online(600));
  assert(screen.view(600).left == unavailable);
  assert(screen.receive(m, 601)); // controller reboot
  Display wrap;
  m.sequence = 65535;
  assert(wrap.receive(m, UINT32_MAX - 20));
  m.sequence = 0;
  assert(wrap.receive(m, 10));
  assert(tx.poll({stopped}, 101, f));
  assert(!decode(encode({status, 2, {stopped, 123}}), m));
  assert(!decode(encode({status, 2, {idle, 1801}}), m));
  assert(!decode(encode({status, 2, {fault}}), m));
  Message ack;
  assert(!reply(m, ack));
  for (int op = 0; op <= 255; ++op) {
    assert(decode(encode({request, 42, {}, uint8_t(op)}), m));
    assert(reply(m, ack) && ack.sequence == 42 && ack.command == op);
    assert(ack.kind == (op == 1 ? accepted : denied));
    assert(!screen.receive(ack, 602));
    assert(!reply(ack, m));
    if (ack.kind == accepted) assert(tx.poll({stopped}, 102, f, true));
  }
}
