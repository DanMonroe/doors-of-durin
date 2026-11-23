# Host motor-control tests

Run `./arduino/Doors_of_Durin/test/host/run-tests.sh` from the repository root. The runner locates the project from its own path, compiles the real `src/motortest1.cpp` with `clang++`, and places binaries in a fresh temporary directory. It builds the existing synthetic-calibration variants and a separate variant that resolves `motor_control_config.h` from the production `include/` directory.

The test-only configuration in `config/motor_control_config.h` uses explicitly synthetic values to exercise calibrated motion paths. They are fixtures only and must not be copied into production configuration or used with hardware.

The suite covers startup and STOP input handling, independent homing and switch bounce, OPEN/CLOSE arbitration and delayed close, automatic targets, finite knob jogs and limits, optional open-limit behavior with the feature on and off, plus timeout and shield-initialization faults. The production-config variant verifies uncalibrated defaults produce no motor steps and that an explicit CLOSE latches the fault state.

Arduino, Wire, Adafruit Motor Shield, AccelStepper, time, inputs, and motor outputs are fakes. Tests verify host-side control flow and commanded steps/releases only; they do not validate physical wiring, electrical disconnect behavior, real library timing, motor current/torque, STOP latency, or mechanical safety. A HIGH open-limit input stands in for either a tripped or disconnected NC switch.
