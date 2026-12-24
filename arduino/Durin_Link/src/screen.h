#pragma once
#include <initializer_list>
#include "link.h"
#include <math.h>
#include <stdio.h>

namespace durin {
class Screen {
  Panel panel;
  console::Diagnostics samples{};
  console::Snapshot current{};
  bool linked=false, dirty=true;
  int page=0;
  uint16_t last[2]={console::unavailable,console::unavailable};
  static constexpr uint16_t night=0x0863, slate=0x1126, gold=0xf690,
      silver=0xd77f, dim=0x8d16, amber=0xfda6, red=0xfbcf;

  static const char* cause(console::Reason r) {
    static const char* const names[]={"","Controller","Reference lost","Calibration",
      "Disconnected","Stale reading","Field too strong","Field too weak",
      "Magnet missing","Invalid reading","Out of range","Tracking","Home"};
    return names[r];
  }
  template<class C>
  static void star(C& c,int x,int y,int r,uint16_t ink) {
    c.drawLine(x-r,y,x+r,y,ink);
    c.drawLine(x,y-r,x,y+r,ink);
    r/=2;
    c.drawLine(x-r,y-r,x+r,y+r,ink);
    c.drawLine(x-r,y+r,x+r,y-r,ink);
  }

  // Project each leaf about its outside hinge. No assumed open endpoint.
  template<class C>
  void leaf(C& c,int side,uint16_t angle) const {
    int dir=side ? -1 : 1, hinge=400-dir*130;
    if (last[side]==console::unavailable) {
      c.text(hinge+dir*65,295,"?",dim,2);
      return;
    }
    auto ink=angle==console::unavailable ? amber : silver;
    float scale=dir*cosf(last[side]*0.00174532925f);
    auto x=[&](int u){return hinge+int(u*scale);};
    for (int inset : {0,5}) {
      c.drawLine(x(inset),219,x(128-inset),219,ink);
      c.drawLine(x(128-inset),219,x(128-inset),377-inset,ink);
      c.drawLine(x(inset),377-inset,x(128-inset),377-inset,ink);
    }
    for (int sign : {-1,1}) {
      c.drawLine(x(64),343,x(64+sign*8),360,ink);
      c.drawLine(x(64),343,x(64+sign*25),356,ink);
      for(int i=0;i<3;++i) {
        int y=315-17*i, spread=41-i*7;
        c.drawLine(x(64),y,x(64+sign*spread),y-23,ink);
        c.drawLine(x(64+sign*spread),y-23,x(64+sign*spread),y-35,ink);
        c.drawLine(x(64+sign*20),y-11,x(64+sign*22),y-29,ink);
      }
    }
    c.drawLine(x(64),261,x(64),345,ink);
    star(c,x(64),245,7,ink);
  }

 public:
  void receive(uint8_t b,uint32_t now) { panel.receive(b,now); }
  void refresh() { dirty=true; }
  void tap(int x,int y) {
    if (y>=416 && y<480 && x>=0 && x<800 && page!=x/200) {
      page=x/200;
      refresh();
    }
  }
  bool update(uint32_t now) {
    auto s=panel.view(now);
    bool online=panel.online(now);
    auto d=panel.diagnostics(now);
    if (!dirty && (page!=1 || d==samples) && linked==online && current.state==s.state && current.left==s.left &&
        current.right==s.right && current.reason==s.reason && current.door==s.door) return false;
    samples=d;
    linked=online;
    current=s;
    if (s.left!=console::unavailable) last[0]=s.left;
    if (s.right!=console::unavailable) last[1]=s.right;
    dirty=false;
    return true;
  }

  template<class C>
  void paint(C& c) const {
    using namespace console;
    c.fillScreen(night);
    c.text(400,28,"Doors of Durin",gold,2);
    c.text(96,27,"USB BENCH",dim);
    c.text(698,27,"SIMULATION",gold);
    c.drawLine(24,55,776,55,slate);
    const char* states[]={"Position unknown","Idle","Opening","Closing",
      "Jogging","Waiting to close","STOP  /  Position unknown","Fault"};
    char detail[80];
    auto s=current;
    const char* title=linked ? states[s.state] : "Link lost";
    if (s.state==fault) {
      snprintf(detail,sizeof detail,"Fault  /  %s%s",s.door==1?"Left: ":s.door==2?"Right: ":"",cause(s.reason));
      title=detail;
    }
    bool uncertain=!linked || s.state==unknown || s.state==stopped || s.state==fault;
    c.text(400,81,title,s.state==fault ? red : uncertain ? amber : silver,1);
    char angles[2][16];
    for(int i=0;i<2;++i) {
      unsigned a=i?s.right:s.left;
      if (a==unavailable) strcpy(angles[i],"--");
      else snprintf(angles[i],sizeof angles[i],"%u.%u",a/10,a%10);
    }
    if (page==0) {
      auto ink=uncertain ? amber : silver;
      for(int r : {130,136,144}) {
        for(int i=-r;i<r;++i) {
          auto y=[&](int j){return 250-int(sqrtf(r*r-j*j));};
          c.drawLine(400+i,y(i),401+i,y(i+1),r==136 ? gold : ink);
        }
        for(int d : {-1,1}) c.drawLine(400+d*r,250,400+d*r,380,ink);
      }
      for(int i=-3;i<=3;++i) star(c,400+24*i,150+4*i*i,i?4:9,gold);
      c.text(400,194,"WEST GATE",gold);
      for(int i=0;i<2;++i) {
        leaf(c,i,i?s.right:s.left);
        int x=i?705:95;
        c.text(x,132,i?"RIGHT":"LEFT",dim);
        c.text(x,171,angles[i],angles[i][0]=='-'?amber:silver,2);
        c.text(x,203,angles[i][0]=='-'?"Unavailable":"degrees",dim);
      }
      c.drawLine(245,380,555,380,gold);
      if (s.left==unavailable || s.right==unavailable)
        c.text(400,398,"Position unverified",amber);
    } else if (page==1) {
      c.text(108,122,"Encoders",gold,1);
      c.text(108,159,"Angle (deg)",dim);
      c.text(108,193,"Raw count",dim);
      for(int i=0;i<2;++i) {
        int x=320+i*300;
        c.text(x,122,i?"RIGHT":"LEFT",dim);
        c.text(x,159,angles[i],silver,1);
        unsigned count=i?samples.right:samples.left;
        char value[8]="--";
        if (count!=unavailable) snprintf(value,sizeof value,"%u",count);
        c.text(x,193,value,dim);
      }
      c.text(400,233,"Limit switches",gold,1);
      c.text(108,267,"Input",dim);
      c.text(320,267,"LEFT",dim);
      c.text(620,267,"RIGHT",dim);
      c.text(108,307,"Closed",dim);
      c.text(108,345,"Open",dim);
      for(int i=0;i<4;++i) {
        unsigned bit=1u<<i;
        bool valid=samples.valid&bit;
        char levels[24]="Unavailable";
        if (valid) snprintf(levels,sizeof levels,"%s / %s",
          samples.raw&bit?"HIGH":"LOW",samples.stable&bit?"HIGH":"LOW");
        c.text(320+300*(i/2),307+38*(i%2),levels,
          !valid ? dim : ((samples.raw^samples.stable)&bit) ? amber : silver);
      }
      c.text(400,390,"Raw / debounced levels     |     Amber = changing",dim);
    } else {
      c.text(400,151,page==2?"Motion profiles":"Sound and lighting",gold,2);
      c.text(400,222,page==2?"Left and right  /  Opening and closing":"Audio level  /  Mute",dim,1);
      c.text(400,274,page==2?"Speed  /  Ease in  /  Ease out":"WLED presets",dim,1);
      c.text(400,358,"Disabled on the one-way bench",amber);
    }
    const char* tabs[]={"Doors","Diagnostics","Speed","Effects"};
    for(int i=0;i<4;++i) {
      int x=i*200;
      c.fillRect(x,416,199,64,i==page ? slate : night);
      c.fillRect(x,416,199,3,i==page ? gold : slate);
      c.text(x+100,449,tabs[i],i==page ? gold : dim,1);
    }
  }
};
}
