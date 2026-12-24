#pragma once
#include "../../Durin_R4/src/console.h"

namespace audio {
enum class Clip : uint8_t { silent, grind, settle, speak, magic, rumble };
inline const char* filename(Clip c) {
  switch(c) {
    case Clip::grind: return "GRIND.MP3";
    case Clip::settle: return "SETTLE.MP3";
    case Clip::speak: return "SPEAK.MP3";
    case Clip::magic: return "MAGIC.MP3";
    case Clip::rumble: return "RUMBLE.MP3";
    default: return "";
  }
}
inline bool moving(console::State s) {
  return s==console::opening || s==console::closing || s==console::jogging;
}

// The speaker is an observer. It never transmits on the motion link.
template<class Player>
class Controller {
  Player& player;
  console::Display link;
  console::Parser parser;
  console::State previous=console::unknown;
  Clip current=Clip::silent;
  bool muted=false, following=false, armed=false;
  uint32_t started=0,trackStart=0;
  uint8_t volume=25;

  void quiet() {
    if(current!=Clip::silent) player.stop();
    current=Clip::silent;
  }
  void start(Clip c,uint32_t now) {
    quiet();
    if(muted || !volume || c==Clip::silent) return;
    if(player.start(filename(c),volume)) {
      trackStart=started=now;
      current=c;
    }
  }
 public:
  explicit Controller(Player& p):player(p){}
  Clip playing() const {return current;}
  void stop() {quiet(); armed=false;}
  void mute(bool value) {muted=value;if(value)stop();}
  void level(uint8_t percent) {
    if(percent>100)return;
    volume=percent;
    if(!volume)stop();
    else if(current!=Clip::silent)player.level(volume);
  }
  // USB preview is available only in the standalone bench build.
  void preview(Clip c,uint32_t now) {
    if(!following)start(c,now);
  }
  void complete(uint32_t now) {
    if(!following && current==Clip::grind)start(Clip::settle,now);
  }
  void receive(uint8_t b,uint32_t now) {
    console::Message m;
    if(!parser.feed(b,m))return;
    if(!link.online(now)){stop();previous=console::unknown;}
    if(!link.receive(m,now))return;
    following=true;
    const auto state=m.data.state;
    if(!moving(state)){
      quiet();
      // Require a fresh non-moving baseline after boot or a communications gap.
      armed=state==console::idle || state==console::delayClose || state==console::unknown;
    } else if(armed && !moving(previous)){
      armed=false;
      start(Clip::grind,now);
    }
    previous=state;
  }
  void tick(uint32_t now) {
    if(current==Clip::silent)return;
    const auto age=uint32_t(now-started);
    if((following && !link.online(now)) || age>=30000UL ||
       (!following && current==Clip::grind && age>=5000UL)) {
      stop();
      return;
    }
    if(!player.service()){
      const auto finished=current;
      quiet();
      // Avoid repeated open attempts on an empty or unreadable track.
      if(finished==Clip::grind && uint32_t(now-trackStart)>=100){
        const uint32_t original=started;
        start(Clip::grind,now);
        started=original;
      }
    }
  }
};
}
