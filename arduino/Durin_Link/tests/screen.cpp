#include "../preview/capture.h"
using namespace console;

int main(int argc,char** argv) {
  durin::Screen screen;
  Capture c;
  auto paint=[&](uint32_t now,const char* name) {
    assert(screen.update(now));
    if(argc==2) {
      c.out=fopen((std::string(argv[1])+"/"+name+".svg").c_str(),"w");
      assert(c.out);
      c.begin(c.out);
    }
    screen.paint(c);
    if(c.out) { fputs("</svg>",c.out); fclose(c.out); c.out=nullptr; }
    assert(c.count("SIMULATION"));
  };
  auto feed=[&](uint32_t now,uint16_t seq,Snapshot s,bool bad=false) {
    auto f=encode({status,seq,s,0});
    if(bad) f.bytes[7]^=1;
    for(auto b:f.bytes) screen.receive(b,now);
  };
  paint(0,"lost");
  assert(c.count("Link lost") && c.count("--")==2);
  feed(10,1,{opening,0,0});
  paint(10,"start");
  auto start=c.lines;
  feed(100,2,{opening,305,612});
  paint(100,"opening");
  assert(c.count("30.5") && c.count("61.2") && c.lines!=start);
  auto moving=c.lines;
  feed(110,3,{stopped});
  paint(110,"stop");
  assert(c.lines==moving && c.count("--")==2 && c.count("STOP  /  Position unknown"));
  feed(200,4,{closing,100,200},true);
  feed(300,3,{opening,0,0});
  assert(!screen.update(609));
  paint(610,"timeout");
  assert(c.count("Link lost") && c.count("--")==2);
  feed(620,0,{closing,unavailable,125});
  paint(620,"reconnect");
  assert(c.count("--")==1 && c.count("12.5"));
  screen.tap(200,416);
  paint(630,"diagnostics");
  assert(c.count("Unavailable")==4 && c.count("12.5"));
  feed(640,1,{fault,unavailable,unavailable,tracking,2});
  paint(640,"fault");
  assert(c.count("Fault  /  Right: Tracking") && c.count("--")==4);
  screen.tap(400,479);
  paint(650,"speed");
  assert(c.count("Fault  /  Right: Tracking") && c.count("Motion profiles"));
  screen.tap(799,479);
  paint(660,"effects");
  assert(c.count("Sound and lighting"));
  screen.tap(800,420);
  screen.tap(20,415);
  assert(!screen.update(670));
  screen.tap(0,416);
  feed(700,2,{idle});
  paint(700,"idle");
  assert(c.count("Idle") && c.count("--")==2 && !c.count("Closed"));
  puts("PASS graphical telemetry, STOP freeze, timeout, recovery, faults and tabs");
}
