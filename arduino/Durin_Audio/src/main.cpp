#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_VS1053.h>
#include "audio.h"

namespace {
constexpr uint8_t cardCS=4;
Adafruit_VS1053 codec(-1,7,6,3);
class Shield {
  File track;
  bool ready=false;
  uint32_t lastWrite=0;
  uint8_t chunk[32];
  uint8_t padding=0;
 public:
  void begin(){
    pinMode(SS,OUTPUT);
    digitalWrite(SS,HIGH);
    pinMode(cardCS,OUTPUT);
    digitalWrite(cardCS,HIGH);
    if(codec.begin()!=4){Serial.println(F("Codec unavailable"));return;}
    codec.setVolume(254,254);
    if(!SD.begin(cardCS)){Serial.println(F("SD unavailable"));return;}
    ready=true;
    Serial.println(F("Audio ready"));
  }
  void level(uint8_t percent){
    const uint8_t attenuation=100-(uint16_t(percent)*88/100);
    codec.setVolume(attenuation,attenuation);
  }
  bool start(const char* name,uint8_t volume){
    if(!ready)return false;
    track=SD.open(name,FILE_READ);
    if(!track || track.isDirectory() || !track.size()){
      track.close();
      Serial.print(F("Missing or empty: "));Serial.println(name);
      return false;
    }
    padding=0;
    level(volume);
    lastWrite=millis();
    return true;
  }
  void stop(){
    codec.setVolume(254,254);
    track.close();
    // Flush decoder state before a different clip. No motor timing runs here.
    codec.softReset();
    codec.sciWrite(VS1053_REG_CLOCKF,0x6000);
    codec.setVolume(254,254);
  }
  bool service(){
    if(!codec.readyForData()){
      if(uint32_t(millis()-lastWrite)<1000)return true;
      Serial.println(F("Decoder stalled"));
      ready=false;
      return false;
    }
    if(track.position()>=track.size()){
      // Feed silence to drain the tail of an MP3 before resetting the codec.
      if(padding>=66)return false;
      memset(chunk,0,sizeof chunk);
      codec.playData(chunk,sizeof chunk);
      ++padding;
    }else{
      int n=track.read(chunk,sizeof chunk);
      if(n<=0){ready=false;Serial.println(F("SD read error"));return false;}
      codec.playData(chunk,uint8_t(n));
    }
    lastWrite=millis();
    return true;
  }
} player;
audio::Controller<Shield> controller(player);
#ifndef DURIN_USB_RX
uint8_t volume=25;
void command(char ch){
  switch(ch){
    case 'x': controller.stop();break;
    case 'm': controller.mute(true);break;
    case 'u': controller.mute(false);break;
    case '+': if(volume<100)volume+=5;controller.level(volume);break;
    case '-': if(volume>0)volume-=5;controller.level(volume);break;
#ifndef DURIN_LISTENER
    case 'g': controller.preview(audio::Clip::grind,millis());break;
    case 'd': controller.complete(millis());break;
    case 's': controller.preview(audio::Clip::settle,millis());break;
    case 'v': controller.preview(audio::Clip::speak,millis());break;
    case 'a': controller.preview(audio::Clip::magic,millis());break;
    case 'r': controller.preview(audio::Clip::rumble,millis());break;
#endif
  }
}
#endif
}
void setup(){
  Serial.begin(115200);
  player.begin();
#ifdef DURIN_USB_RX
  Serial.println(F("USB status listener"));
#elif defined(DURIN_LISTENER)
  Serial.println(F("R4.5 audio listener"));
  Serial1.begin(115200);
#else
  Serial.println(F("USB preview: g d s v a r x m u + -"));
#endif
}
void loop(){
#ifdef DURIN_USB_RX
  for(uint8_t i=0;i<64 && Serial.available();++i)controller.receive(Serial.read(),millis());
#else
  for(uint8_t i=0;i<16 && Serial.available();++i)command(Serial.read());
#ifdef DURIN_LISTENER
  for(uint8_t i=0;i<64 && Serial1.available();++i)controller.receive(Serial1.read(),millis());
#endif
#endif
  controller.tick(millis());
}
