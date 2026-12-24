#pragma once
#include "../../Durin_R4/src/diagnostics.h"

namespace durin {
class Sender {
  console::Publisher publisher;
 public:
  template<class Port>
  void send(Port& port, console::Snapshot view, uint32_t now) {
    console::Frame frame;
    // Do not queue history or consume a transition when the port is full.
    if (port.availableForWrite() < int(sizeof frame.bytes)) return;
    if (publisher.poll(view, now, frame)) port.write(frame.bytes, sizeof frame.bytes);
  }
};

class Panel {
  console::Frame window{};
  uint8_t used=0;
  uint16_t sequence=0;
  bool expecting=false;
  console::Diagnostics samples{};
  console::Display display;
 public:
  bool online(uint32_t now) const { return display.online(now); }
  void receive(uint8_t byte, uint32_t now) {
    window.bytes[used++]=byte;
    if (used<sizeof window.bytes) return;
    console::Message message;
    if (console::decode(window,message)) {
      expecting=display.receive(message,now);
      if (expecting) {
        samples={};
        sequence=message.sequence;
      }
      used=0;
    } else if (expecting && online(now) &&
               console::decodeDiagnostics(window,sequence,samples)) {
      expecting=false;
      used=0;
    } else {
      // Only the immediately following frame may supply samples.
      expecting=false;
      memmove(window.bytes,window.bytes+1,--used);
    }
  }
  console::Diagnostics diagnostics(uint32_t now) const {
    return online(now) ? samples : console::Diagnostics{};
  }
  console::Snapshot view(uint32_t now) const { return display.view(now); }
  const char* label(uint32_t now) const {
    if (!display.online(now)) return "Link lost";
    switch (view(now).state) {
      case console::idle: return "Idle";
      case console::opening: return "Opening";
      case console::closing: return "Closing";
      case console::jogging: return "Jogging";
      case console::delayClose: return "Waiting to close";
      case console::stopped: return "Stopped - position unknown";
      case console::fault: return "Fault - position unknown";
      default: return "Position unknown";
    }
  }
};
}
