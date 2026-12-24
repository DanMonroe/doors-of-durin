#include <Arduino.h>
#include "../../Durin_Audio/src/audio.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
void setup();
void loop();

struct Speaker {
  bool playing=false;
  bool start(const char* name,uint8_t){
    assert(!strcmp(name,"GRIND.MP3"));
    playing=true;
    return true;
  }
  void stop(){playing=false;}
  bool service(){return playing;}
} speaker;
audio::Controller<Speaker> listener(speaker);
#include "../preview/capture.h"
#include "bench_port.h"
durin::Panel panel;

static durin::Screen screen;
static Capture canvas;
static bool virtualPorts=false;

// Only the test process uses this pipe. No return data goes to the controller.
static void deliver(const uint8_t* frame,uint32_t now) {
  uint8_t mega[16],lcd[16];
  if(virtualPorts){
    printf("TX ");
    for(int i=0;i<16;++i) printf("%02x",unsigned(frame[i]));
    puts("");
    fflush(stdout);
    if(fread(mega,1,16,stdin)!=16 || fread(lcd,1,16,stdin)!=16) std::abort();
    assert(!memcmp(mega,frame,16) && !memcmp(lcd,frame,16));
  } else {
    memcpy(mega,frame,16);
    memcpy(lcd,frame,16);
  }
  for(auto b:mega) listener.receive(b,now);
  for(auto b:lcd){
    panel.receive(b,now);
    screen.receive(b,now);
  }
}

static void observe(uint32_t now){
  listener.tick(now);
  if(screen.update(now)) screen.paint(canvas);
}

static void checkpoint(const char* title,bool playing){
  assert(canvas.count(title)==1 && speaker.playing==playing);
  if(virtualPorts) printf("EVENT %d %s\n",int(playing),title);
}

static void tick(int n,bool connected=true){
  while(n--){
    FakeArduino::advance();
    loop();
    if(Serial.pending){
      Serial.pending=false;
      if(connected) deliver(Serial.bytes,millis());
    }
    observe(millis());
  }
}
int main(int argc,char** argv){
  virtualPorts=argc==2 && !strcmp(argv[1],"--ports");
  FakeArduino::reset();
  FakeArduino::setDigital(11,LOW);
  FakeArduino::setDigital(12,LOW);
  setup();
  Serial.capacity=15;
  tick(60);
  assert(!strcmp(panel.label(millis()),"Link lost"));
  Serial.capacity=16;
  tick(1);
  assert(!strcmp(panel.label(millis()),"Position unknown"));
  assert(!speaker.playing);
  FakeArduino::setAnalog(A0,340);
  tick(100);
  assert(!speaker.playing && consoleSnapshot().state==console::idle);
  FakeArduino::setAnalog(A0,1023);
  tick(60);
  FakeArduino::setAnalog(A0,520);
  tick(55);
  assert(speaker.playing && consoleSnapshot().state==console::opening);
  assert(!strcmp(panel.label(millis()),"Opening"));
  checkpoint("Opening",true);
  FakeArduino::setDigital(11,HIGH);
  FakeArduino::setDigital(12,HIGH);
  tick(300);
  assert(!speaker.playing);
  FakeArduino::setAnalog(A0,1023);
  tick(60);
  FakeArduino::setAnalog(A0,340);
  tick(55);
  assert(speaker.playing);
  FakeArduino::setDigital(2,HIGH);
  tick(1);
  assert(!speaker.playing && consoleSnapshot().state==console::stopped);
  checkpoint("STOP  /  Position unknown",false);
  assert(panel.view(millis()).state==console::stopped);
  assert(panel.view(millis()).left==console::unavailable);
  FakeArduino::setDigital(2,LOW);
  FakeArduino::setAnalog(A0,1023);
  tick(80);
  FakeArduino::setAnalog(A0,340);
  tick(60);
  assert(speaker.playing);
  checkpoint("Closing",true);
  tick(510,false);
  checkpoint("Link lost",false);
  assert(!speaker.playing);
  assert(!strcmp(panel.label(millis()),"Link lost"));
  tick(120);
  assert(panel.view(millis()).state==console::closing);
  assert(!speaker.playing);
  checkpoint("Closing",false);
  // From here on, inject listener-only fixtures after a full timeout.
  const uint32_t base=millis()+600;
  auto send=[&](console::Frame f,uint32_t offset){
    deliver(f.bytes,base+offset);
    observe(base+offset);
  };
  observe(base);
  const uint16_t seq=console::get(Serial.bytes+4)+1;
  auto status=[&](int delta,console::Snapshot s){
    return console::encode({console::status,uint16_t(seq+delta),s,0});
  };
  send(status(0,{console::idle}),0);
  checkpoint("Idle",false);
  auto moving=status(1,{console::opening,295,500});
  send(moving,100);
  checkpoint("Opening",true);
  assert(canvas.count("29.5") && canvas.count("50.0"));
  screen.tap(300,448);
  send(console::diagnosticFrame(seq+1,{15,5,1,1234,3072}),101);
  assert(canvas.count("1234") && canvas.count("3072") && speaker.playing);
  screen.tap(100,448);
  auto bad=status(2,{console::idle});
  bad.bytes[14]^=1;
  send(bad,200);
  send(status(0,{console::idle}),300);
  send(moving,599);
  checkpoint("Opening",true);
  observe(base+600);
  checkpoint("Link lost",false);
  assert(canvas.count("--")==2);
  send(status(3,{console::opening,320,550}),601);
  checkpoint("Opening",false);
  send(status(4,{console::idle}),700);
  checkpoint("Idle",false);
  send(status(5,{console::closing,250,450}),800);
  checkpoint("Closing",true);
  send(status(6,{console::fault,console::unavailable,console::unavailable,
                 console::tracking,2}),801);
  checkpoint("Fault  /  Right: Tracking",false);
  assert(canvas.count("--")==2);
  puts("PASS simulated R4 motion -> USB -> panel + Mega audio, STOP, dropout and reconnect");
}
