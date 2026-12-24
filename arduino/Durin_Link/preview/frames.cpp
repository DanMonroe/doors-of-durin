// Render synthetic USB status through the production decoder and drawing code.
#include "capture.h"
using namespace console;

int main() {
  Capture canvas;
  for (unsigned step=0;step<=60;++step) {
    // These are animation samples, never hardware calibration.
    uint16_t l=step*15, r=step*13;
    for (auto state : {idle,opening,closing,stopped,fault,unknown,jogging}) {
      durin::Screen panel;
      auto send=[&](uint16_t seq, Snapshot s) {
        for(auto b:encode({status,seq,s,0}).bytes) panel.receive(b,seq*100);
        panel.update(seq*100);
      };
      send(0,{idle,l,r});
      switch (state) {
        case stopped: send(1,{stopped}); break;
        case fault: send(1,{fault,unavailable,unavailable,tracking,2}); break;
        case unknown: break; // No second frame. Exercise the receiver timeout.
        case jogging: send(1,{jogging,unavailable,r}); break;
        default: send(1,{state,l,r});
      }
      for(int tab=0;tab<4;++tab) {
        panel.tap(100+200*tab,448);
        panel.update(state==unknown ? timeoutMs : 100);
        printf("%u %d %d ",step,state,tab);
        canvas.begin(stdout);
        panel.paint(canvas);
        puts("</svg>");
      }
    }
  }

  // Unverified positions share one frame per tab, independent of the last angle.
  for (int kind=0;kind<2;++kind) {
    durin::Screen panel;
    Snapshot s = kind ? Snapshot{fault,unavailable,unavailable,disconnected,1}
                      : Snapshot{unknown};
    for(auto b:encode({status,1,s,0}).bytes) panel.receive(b,100);
    for(int tab=0;tab<4;++tab) {
      panel.tap(100+200*tab,448);
      panel.update(100);
      printf("incident %d %d ",kind,tab);
      canvas.begin(stdout);
      panel.paint(canvas);
      puts("</svg>");
    }
  }

  // Independent electrical fixtures. No connection to the door animation.
  for(unsigned mask=0;mask<256;++mask) {
    for(unsigned sensors=0;sensors<4;++sensors) {
      durin::Screen panel;
      panel.tap(300,448);
      for(auto b:encode({status,0,{idle},0}).bytes) panel.receive(b,0);
      Diagnostics d;
      d.valid=15;
      d.raw=mask&15;
      d.stable=mask>>4;
      if (sensors&1) d.left=1234;
      if (sensors&2) d.right=3072;
      for(auto b:diagnosticFrame(0,d).bytes) panel.receive(b,0);
      panel.update(0);
      printf("test %u %u ",mask,sensors);
      canvas.begin(stdout);
      panel.paint(canvas);
      puts("</svg>");
    }
  }
}
