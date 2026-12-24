#include "../src/link.h"
#include <cassert>
#include <cstdio>
int main(int argc, char** argv) {
  assert(argc==2);
  auto file=fopen(argv[1],"rb");
  assert(file);
  durin::Panel panel;
  for(int i=0;i<132;++i){
    if(i<100 || i>=112){
      console::Frame frame;
      assert(fread(&frame,1,sizeof frame,file)==sizeof frame);
      console::Message m;
      assert(console::decode(frame,m) && m.sequence==i && m.kind==console::status);
      for(auto b:frame.bytes) panel.receive(b,i*100);
    }
    auto state=panel.view(i*100).state;
    if(i==15) assert(state==console::opening);
    if(i==45) assert(state==console::stopped);
    if(i==104) assert(!strcmp(panel.label(i*100),"Link lost"));
    if(i==112) assert(state==console::closing);
    if(i==131) assert(state==console::idle);
  }
  fclose(file);
  puts("PASS Python demo -> C++ panel");
}
