# Technical guide

## Problem and scope
IA25 — Remote Machine Monitoring. The core prototype observes nearby obstacles from a rotating range sensor and displays local directional samples. It does not diagnose machine faults, measure height or replace certified monitoring instrumentation.

## Bill of materials

| Qty | Part | Role |
| --- | --- | --- |
| 1 | ESP32 DevKit | Controller, HTTP service, local access point |
| 1 | HC-SR04 | Ultrasonic distance sensor |
| 1 | 28BYJ-48 stepper | Rotating platform |
| 1 | ULN2003 board | Motor coil driver |
| 1 set | Breadboard, jumpers and ECHO level converter | Interconnections |
| As required | Correctly rated regulated 5 V supply | Motor/sensor power |
| 1 | USB data cable and laptop/browser | Flash and visualize |

## Pin map — final sketch

| ESP32 | Connection |
| --- | --- |
| GPIO 16 | ULN2003 IN1 |
| GPIO 17 | ULN2003 IN2 |
| GPIO 18 | ULN2003 IN3 |
| GPIO 19 | ULN2003 IN4 |
| GPIO 25 | HC-SR04 TRIG |
| GPIO 26 | HC-SR04 ECHO through proper 3.3 V level conversion |
| GND | Common signal reference |

Use the report's circuit diagram for the signal-level configuration. Power off before rewiring. Do not connect the 5 V ECHO signal directly to the ESP32 input, drive a motor coil from a GPIO, or connect separate positive power rails together without an appropriate design. Verify the module variants, ratings and physical mounting. Stop rotation if the mechanism binds, wiring twists or the motor overheats. This is a bench project, not safety-critical equipment.

## Firmware operation
1. Initialize motor outputs, trigger and echo input.
2. Begin the local access point and web server.
3. On Start, apply an eight-phase motor sequence and reverse at the software end points.
4. Trigger sonar every nominal 65 ms; measure rising/falling echo edges in the interrupt.
5. Convert valid echo width to centimeters, update the corresponding angular bin.
6. Publish state as JSON and render in browser.
7. Stop releases motor outputs; Clear resets stored bins.

The final build uses software position counting only. Before powering, align the physical scanner's starting direction. Calibration, a homing reference and encoder are possible improvements.

## Local HTTP API

| Route | Method in final sketch | Description |
| --- | --- | --- |
| / | GET | Embedded web dashboard |
| /data | GET | JSON: a (angle °), d (distance cm, 0 = no echo), r (running), p (91 range bins) |
| /start | GET/POST | Start rotation |
| /stop | GET/POST | Stop and release outputs |
| /clear | GET/POST | Reset stored scan |

Serial control: S starts; X stops. Commands are designed for the trusted local lab network only. There is no internet authentication, authorization or TLS.

## Archived builds

- ECHO_Vision, ECHO_180: earlier sweep versions.
- ECHO_180_Fixed: interrupt-based range acquisition.
- ECHO_Direct_Control: HTTP and serial control experiments.
- ECHO_3D_Live: final live build recommended for the report.
- archive/: original desktop dashboard variants, radar, experimental IMU and camera features. Pin maps and dependencies vary; follow each package's own documentation, not the final pin map blindly.
