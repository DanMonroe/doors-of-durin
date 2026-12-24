#include <Arduino.h>
#include "link.h"

durin::Panel panel;
void setup() { Serial.begin(115200); }

static void angle(char (&out)[8],uint16_t tenths) {
  if (tenths==console::unavailable) strcpy(out,"--");
  else snprintf(out,sizeof out,"%u.%u",unsigned(tenths/10),unsigned(tenths%10));
}

void loop() {
  for (int n=0; n<64 && Serial.available(); ++n) panel.receive(Serial.read(), millis());
  static uint32_t last=0;
  static console::State previous=console::unknown;
  uint32_t now=millis();
  auto s=panel.view(now);
  if ((s.state==previous && now-last<250) || !Serial) return;
  previous=s.state;
  last=now;
  char left[8], right[8];
  angle(left,s.left);
  angle(right,s.right);
  Serial.printf("%s L=%s R=%s reason=%u door=%u\n",panel.label(now),
    left,right,unsigned(s.reason),unsigned(s.door));
}
