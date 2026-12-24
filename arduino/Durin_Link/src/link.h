#pragma once
#include "../../Durin_R4/src/console.h"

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
  console::Parser parser;
  console::Display display;
 public:
  void receive(uint8_t byte, uint32_t now) {
    console::Message message;
    if (parser.feed(byte, message)) display.receive(message, now);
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
