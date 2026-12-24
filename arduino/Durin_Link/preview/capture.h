#pragma once
#include "../src/screen.h"
#include <cassert>
#include <string>
#include <vector>
#include <array>
#include <algorithm>



// Record geometry and captions from the same drawing code as the ESP32.
// Optional SVG output uses desktop fonts for layout review.
struct Capture {
  std::vector<std::string> labels;
  std::vector<std::array<int,4>> lines;
  FILE* out=nullptr;
  void begin(FILE* file) {
    out=file;
    fputs("<svg xmlns='http://www.w3.org/2000/svg' width='800' height='480' viewBox='0 0 800 480' text-anchor='middle' dominant-baseline='central'>",out);
  }
  static unsigned rgb(unsigned v) {
    return ((v&0xf800)<<8) | ((v&0x7e0)<<5) | ((v&31)<<3);
  }
  void fillRect(int x,int y,int w,int h,unsigned color) {
    assert(x>=0 && y>=0 && x+w<=800 && y+h<=480);
    if(out) fprintf(out,"<rect x='%d' y='%d' width='%d' height='%d' fill='#%06x'/>",x,y,w,h,rgb(color));
  }
  void fillScreen(unsigned color) {
    labels.clear();
    lines.clear();
    fillRect(0,0,800,480,color);
  }
  void drawLine(int x,int y,int u,int v,unsigned color) {
    assert(x>=0 && x<800 && u>=0 && u<800 && y>=0 && y<480 && v>=0 && v<480);
    lines.push_back({x,y,u,v});
    if(out) fprintf(out,"<path d='M%d %d L%d %d' stroke='#%06x'/>",x,y,u,v,rgb(color));
  }
  void text(int x,int y,const char* s,unsigned color,int size=0) {
    labels.emplace_back(s);
    if(out) fprintf(out,"<text x='%d' y='%d' fill='#%06x' font-family='%s' font-size='%d' font-weight='%s'>%s</text>",
      x,y,rgb(color),size==2?"Georgia":"Arial",size==2?36:size?24:18,size?"bold":"normal",s);
  }
  int count(const char* s) const {return std::count(labels.begin(),labels.end(),s);}
};
