#include "../preview/capture.h"
using namespace console;

int main() {
  durin::Panel panel;
  Parser legacy;
  Message message;
  int accepted=0;
  auto send=[&](Frame f,uint32_t now) {
    for(auto b:f.bytes) {
      if (legacy.feed(b,message)) {
        assert(message.kind==status);
        ++accepted;
      }
      panel.receive(b,now);
    }
  };
  auto statusAt=[&](uint16_t seq,uint32_t now) {
    send(encode({status,seq,{opening,100,200},0}),now);
  };
  Diagnostics d{15,5,9,0,4095}, empty{};
  auto companion=diagnosticFrame(65535,d);
  send(companion,0);
  assert(!panel.online(0));
  statusAt(65535,1);
  send(companion,2);
  assert(panel.diagnostics(2)==d && accepted==1);
  send(diagnosticFrame(65535,empty),3);
  assert(panel.diagnostics(3)==d);
  statusAt(0,100);
  assert(panel.diagnostics(100)==empty && accepted==2);
  send(companion,101);
  assert(panel.diagnostics(101)==empty);
  statusAt(1,200);
  auto bad=diagnosticFrame(1,d);
  bad.bytes[8]^=1;
  send(bad,201);
  assert(panel.diagnostics(201)==empty && panel.view(201).left==100);
  for (auto invalid : {Diagnostics{16,0,0},Diagnostics{1,2,0},Diagnostics{2,0,1},
                       Diagnostics{15,0,0,4096,0},Diagnostics{15,0,0,0,4096}}) {
    Diagnostics out;
    assert(!decodeDiagnostics(diagnosticFrame(1,invalid),1,out));
  }
  statusAt(2,300);
  send(diagnosticFrame(2,d),799);
  assert(panel.diagnostics(799)==d && !panel.online(800));
  assert(panel.diagnostics(800)==empty);
  send(diagnosticFrame(2,d),801);
  assert(!panel.online(801));
  statusAt(0,900);
  assert(panel.diagnostics(900)==empty && accepted==5);
  assert(panel.view(900).right==200 && panel.view(900).state==opening);

  durin::Screen screen;
  Capture c;
  screen.tap(300,450);
  for(auto b:encode({status,7,{stopped},0}).bytes) screen.receive(b,0);
  assert(screen.update(0));
  for(auto b:diagnosticFrame(7,{7,5,6,1234,unavailable}).bytes) screen.receive(b,1);
  assert(screen.update(1));
  screen.paint(c);
  assert(c.count("STOP  /  Position unknown") && c.count("--")==3);
  assert(c.count("HIGH / LOW") && c.count("LOW / HIGH") && c.count("HIGH / HIGH"));
  assert(c.count("Unavailable")==1 && c.count("1234")==1);
  assert(screen.update(500));
  screen.paint(c);
  assert(c.count("Link lost") && c.count("Unavailable")==4 && !c.count("1234"));
  puts("PASS diagnostic pairing, legacy parsing, validity, isolation, timeout and reconnect");
}
