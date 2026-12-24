// UNO R4 WiFi, USB bench only. No motor shield. No AS5600 configuration writes.
#include <Wire.h>
constexpr uint8_t mux = 0x70, sensor = 0x36;
bool selectMask(uint8_t mask) {
  Wire1.beginTransmission(mux);
  Wire1.write(mask);
  return Wire1.endTransmission() == 0;
}
int readRegister(uint8_t reg, uint8_t count) {
  Wire1.beginTransmission(sensor);
  Wire1.write(reg);
  if (Wire1.endTransmission() != 0 || Wire1.requestFrom(sensor, count) != count) return -1;
  int value = 0;
  while (count--) value = (value << 8) | Wire1.read();
  return value;
}
void reportChannel(uint8_t channel) {
  Serial.print(channel ? "R " : "L ");
  if (!selectMask(1 << channel)) {Serial.println("MUX ERROR"); return;}
  int status = readRegister(0x0B,1);
  if (status < 0) {Serial.println("SENSOR ERROR"); return;}
  if (status & 0x08) {Serial.println("FIELD TOO STRONG"); return;}
  if (status & 0x10) {Serial.println("FIELD TOO WEAK"); return;}
  if (!(status & 0x20)) {Serial.println("NO MAGNET"); return;}
  int raw = readRegister(0x0C,2);
  if (raw < 0 || raw > 4095) {Serial.println("ANGLE ERROR"); return;}
  Serial.print(raw); Serial.print(" counts  "); Serial.print(raw * 360.0 / 4096, 2); Serial.println(" deg");
}
void setup() {
  Serial.begin(115200);
  Wire1.begin();
  Wire1.setClock(100000);
}
void loop() {
  reportChannel(0);
  reportChannel(1);
  if (!selectMask(0)) Serial.println("MUX DISCONNECT ERROR");
  delay(250);
}
