#include <Arduino.h>
#include "../../Durin_Audio/src/audio.h"
#include <cassert>
#include <cstdio>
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
#include "../src/link.h"
#include "bench_port.h"
durin::Panel panel;

static void tick(int n,bool connected=true){
  while(n--){
    FakeArduino::advance();
    loop();
    if(Serial.pending){
      Serial.pending=false;
      if(connected) for(auto b:Serial.bytes){
        panel.receive(b,millis());
        listener.receive(b,millis());
      }
    }
    listener.tick(millis());
  }
}
int main(){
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
  assert(panel.view(millis()).state==console::stopped);
  assert(panel.view(millis()).left==console::unavailable);
  FakeArduino::setDigital(2,LOW);
  FakeArduino::setAnalog(A0,1023);
  tick(80);
  FakeArduino::setAnalog(A0,340);
  tick(60);
  assert(speaker.playing);
  tick(510,false);
  assert(!speaker.playing);
  assert(!strcmp(panel.label(millis()),"Link lost"));
  tick(120);
  assert(panel.view(millis()).state==console::closing);
  assert(!speaker.playing);
  puts("PASS simulated R4 motion -> USB -> panel + Mega audio, STOP, dropout and reconnect");
}
