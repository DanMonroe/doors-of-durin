#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <Adafruit_GFX.h>
#include <Fonts/FreeSerifBold18pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include "screen.h"

class Canvas : public GFXcanvas16 {
 public:
  Canvas() : GFXcanvas16(800,480,false) {}
  bool allocate() {
    buffer = static_cast<uint16_t*>(ps_malloc(800*480*2));
    buffer_owned = true;
    setTextWrap(false);
    return buffer != nullptr;
  }
  void text(int x,int y,const char* s,uint16_t ink,int size=0) {
    setFont(size==2 ? &FreeSerifBold18pt7b : size ? &FreeSansBold12pt7b : &FreeSans9pt7b);
    int16_t a,b;
    uint16_t w,h;
    getTextBounds(s,0,0,&a,&b,&w,&h);
    setCursor(x-a-w/2,y-b-h/2);
    setTextColor(ink);
    print(s);
  }
};

static esp_panel::board::Board board;
static Canvas canvas;
static durin::Screen screen;
static bool ready;

void setup() {
  Serial.begin(115200);
  ready = psramFound() && board.init() && board.begin() &&
          board.getLCD() && board.getTouch() && canvas.allocate();
  if (!ready) Serial.println("Panel initialization failed");
}

void loop() {
  if (!ready) return;
  for (int i=0; i<64 && Serial.available(); ++i) screen.receive(Serial.read(),millis());
  static uint32_t touched;
  if (millis()-touched >= 25) {
    touched=millis();
    esp_panel::drivers::TouchPoint point{};
    if (board.getTouch()->readPoints(&point,1,0)>0) screen.tap(point.x,point.y);
  }
  if (screen.update(millis())) {
    screen.paint(canvas);
    if (!board.getLCD()->drawBitmap(0,0,800,480,
        reinterpret_cast<const uint8_t*>(canvas.getBuffer()))) screen.refresh();
  }
}
