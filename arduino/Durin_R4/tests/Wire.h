#pragma once
// Host-only stand-in for the secondary I2C bus and USB serial console.
#include <cassert>
#include <cstdint>
#include <sstream>
#include <vector>

struct FakeBus {
    int addr=0, reg=0, mask=0, status=0x20, raw=1024;
    bool muxError=false, sensorError=false, shortRead=false;
    std::vector<int> selections;
    void begin() {}
    void setClock(int hz) { assert(hz==100000); }
    void beginTransmission(int a) { assert(a==0x70 || a==0x36); addr=a; }
    void write(int v) {
        if (addr==0x70) {
            assert(v==0 || v==1 || v==2);
            selections.push_back(v);
            mask=v;
        } else {
            assert(mask && !muxError && (v==11 || v==12));
            reg=v;
        }
    }
    int endTransmission() { return addr==0x70 ? muxError : sensorError; }
    int requestFrom(int a,int n) {
        assert(a==0x36 && n==(reg==11?1:2));
        return shortRead && n==2 ? 1 : n;
    }
    int read() {
        if(reg==11) return status;
        int angle=mask==1?raw:2048;
        return reg++==12 ? angle>>8 : angle&255;
    }
} Wire1;

struct Console {
    std::ostringstream out;
    void begin(int baud) {assert(baud==115200);}
    template<class T> void print(T v) {out<<v;}
    void print(double v,int) {out<<v;}
    void println(const char* v) {out<<v<<'\n';}
} Serial;
inline void delay(unsigned long) {}
