#include <Arduino.h>
#include "../src/audio.h"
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
console::Publisher publisher;

static void tick(int n,bool connected=true){
  while(n--){
    FakeArduino::advance();
    loop();
    console::Frame frame;
    if(publisher.poll(consoleSnapshot(),millis(),frame) && connected)
      for(auto b:frame.bytes)listener.receive(b,millis());
    listener.tick(millis());
  }
}
int main(){
  FakeArduino::reset();
  FakeArduino::setDigital(11,LOW);
  FakeArduino::setDigital(12,LOW);
  setup();
  tick(60);
  assert(!speaker.playing);
  FakeArduino::setAnalog(A0,340);
  tick(100);
  assert(!speaker.playing && consoleSnapshot().state==console::idle);
  FakeArduino::setAnalog(A0,1023);
  tick(60);
  FakeArduino::setAnalog(A0,520);
  tick(55);
  assert(speaker.playing && consoleSnapshot().state==console::opening);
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
  FakeArduino::setDigital(2,LOW);
  FakeArduino::setAnalog(A0,1023);
  tick(80);
  FakeArduino::setAnalog(A0,340);
  tick(60);
  assert(speaker.playing);
  tick(510,false);
  assert(!speaker.playing);
  tick(120);
  assert(!speaker.playing);
  puts("PASS simulated R4 motion -> R4.5 frames -> Mega audio, STOP, dropout and reconnect");
}
