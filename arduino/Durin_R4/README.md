# UNO R4 WiFi | R4.1 encoder bench

This is a separate, motor-free PlatformIO project. Keep the R3 installation intact. The entry point includes the [same sketch](../../bench/DurinEncoders/DurinEncoders.ino) used by Arduino IDE. Keep the full repository layout.

1. Read the [bench checkpoint](../../bench/README.md). Use only the isolated R4 WiFi with the short Qwiic harness. No motor shield or motor supply.
2. From this directory build with `pio run -e r4_encoder_bench`. The first run needs access to the PlatformIO registry.
3. Only after confirming the isolated board and its port with `pio device list`, use PlatformIO Upload for that board. Open the serial monitor at 115200 baud. Never upload this diagnostic to an installed controller.
4. Turn one magnet at a time. Check the matching channel, wraparound and field errors per the handbook. Record both readings before extending the cables.

## Offline check

From this directory with a C++17 compiler run

```sh
c++ -std=c++17 -Wall -Wextra -Werror -Itests tests/encoder.cpp -o /tmp/durin-encoder-test
/tmp/durin-encoder-test
```

A successful run exits silently. It exercises the shared diagnostic with fake Wire1 and Serial objects. It cannot establish board compatibility, physical wiring, real bus timeouts or motor safety. The blocking bench loop must stay separate from future motion firmware.

## Next development gates

Confirm a real R4 build and bench readings. Then port the R3 motion logic behind board-specific interfaces and rerun its regressions. Resolve lost position reference and idle limit inconsistencies before commissioning. Follow the [motor handoff](../../notes/HANDOFF.md) and [upgrade plan](../../notes/controller-upgrade.md).
