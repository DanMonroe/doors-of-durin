#include "../src/audio.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace audio;
struct Fake {
  bool ok=true,running=false;
  int starts=0,stops=0,volume=0;
  const char* last=nullptr;
  bool start(const char* name,int v) {
    last=name;
    ++starts;
    volume=v;
    return running=ok;
  }
  void stop(){running=false;++stops;}
  void level(int v){volume=v;}
  bool service(){return running;}
};
struct Rig {
  Fake p;
  Controller<Fake> c{p};
  uint16_t seq=0;
  void send(console::State state,uint32_t now,bool corrupt=false){
    console::Snapshot s;
    s.state=state;
    if(state==console::fault)s.reason=console::controller;
    auto f=console::encode({console::status,seq++,s,0});
    if(corrupt)f.bytes[9]^=1;
    for(auto b:f.bytes)c.receive(b,now);
  }
};
int main(){
  Rig a;
  a.send(console::opening,0);
  assert(!a.p.running);
  a.send(console::idle,50);
  a.send(console::opening,100);
  assert(a.p.running && !strcmp(a.p.last,"GRIND.MP3"));
  a.send(console::opening,150);
  assert(a.p.starts==1);
  a.p.running=false;
  a.c.tick(250);
  assert(a.p.starts==2);
  a.send(console::delayClose,300);
  assert(!a.p.running);
  a.send(console::closing,400);
  assert(a.p.running);
  a.send(console::stopped,410);
  assert(!a.p.running);
  a.send(console::idle,420);
  a.send(console::jogging,500);
  assert(a.p.running);
  a.send(console::fault,510);
  assert(!a.p.running);
  a.send(console::idle,600);
  a.send(console::opening,700);
  a.send(console::opening,900,true);
  a.c.tick(1200);
  assert(!a.p.running);
  a.send(console::opening,1210);
  assert(!a.p.running);
  a.send(console::idle,1220);
  a.send(console::opening,1230);
  assert(a.p.running);
  a.c.mute(true);
  a.c.mute(false);
  a.send(console::opening,1240);
  assert(!a.p.running);
  a.send(console::idle,1300);
  a.p.ok=false;
  int count=a.p.starts;
  a.send(console::opening,1350);
  a.send(console::opening,1450);
  assert(!a.p.running && a.p.starts==count+1);
  Rig interrupted;
  interrupted.send(console::idle,0);
  interrupted.send(console::opening,100);
  assert(interrupted.p.running);
  interrupted.c.level(0);
  interrupted.c.level(75);
  interrupted.send(console::opening,200);
  assert(!interrupted.p.running && interrupted.p.starts==1);
  interrupted.send(console::idle,300);
  interrupted.send(console::closing,400);
  assert(interrupted.p.running && interrupted.p.volume==75);
  interrupted.c.tick(900);
  interrupted.send(console::closing,901);
  interrupted.c.complete(902);
  interrupted.c.preview(Clip::speak,903);
  assert(!interrupted.p.running && interrupted.p.starts==2);
  Rig b;
  b.c.complete(0);
  assert(!b.p.running);
  b.c.preview(Clip::grind,10);
  b.c.level(42);
  assert(b.p.volume==42);
  b.c.complete(300);
  assert(!strcmp(b.p.last,"SETTLE.MP3"));
  b.p.running=false;
  b.c.tick(450);
  assert(!b.p.running && b.p.starts==2);
  b.c.preview(Clip::grind,UINT32_MAX-100);
  b.c.tick(4900);
  assert(!b.p.running);
  b.c.preview(Clip::speak,6000);
  b.c.stop();
  assert(!b.p.running);
  b.c.preview(Clip::grind,6100);
  b.p.running=false;
  b.c.tick(6101);
  assert(!b.p.running);
  puts("PASS Mega audio policy, R4.5 frames, fault, link loss and playback");
}
