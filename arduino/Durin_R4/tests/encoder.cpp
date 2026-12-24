#include "../../../bench/DurinEncoders/DurinEncoders.ino"

void expect(const char* result) {
    Serial.out.str("");
    reportChannel(0);
    assert(Serial.out.str()==std::string("L ")+result+"\n");
}
int main() {
    setup();
    loop();
    assert((Wire1.selections==std::vector<int>{1,2,0}));
    assert(Serial.out.str()=="L 1024 counts  90 deg\nR 2048 counts  180 deg\n");
    Wire1.status=0; expect("NO MAGNET");
    Wire1.status=0x30; expect("FIELD TOO WEAK");
    Wire1.status=0x28; expect("FIELD TOO STRONG");
    Wire1.status=0x20;
    Wire1.raw=4096; expect("ANGLE ERROR");
    Wire1.shortRead=true; expect("ANGLE ERROR");
    Wire1.sensorError=true; expect("SENSOR ERROR");
    Wire1.muxError=true; expect("MUX ERROR");
}
