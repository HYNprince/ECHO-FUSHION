# ECHO VISION — 180° Spatial Scanner

**FUSION 2026 • Team CMD+Q • KPR Institute of Engineering and Technology**

An ESP32-based, low-cost spatial sensing prototype for remote observation around machinery (Industrial Automation & Robotics, problem statement IA25). A rotating ultrasonic sensor acquires directional ranges across a nominal 180° sector. The ESP32 serves a local browser dashboard with live scan controls and a spatial perspective preview.

**Status:** Integrated bench prototype; provisional TRL 4. The team reported a working final laboratory demonstration. This is a prototype, not a calibrated industrial safety or true volumetric mapping system.

## Project submission

| Evidence | Location |
| --- | --- |
| Full Arduino firmware | [ECHO_3D_Live.ino](firmware/ECHO_3D_Live/ECHO_3D_Live.ino) |
| Firmware evolution | [firmware/](firmware/) |
| Standalone presentation preview | [web/index.html](web/index.html) |
| Final project report | [PDF](docs/Fusion_ECHO_Vision_Project_Report.pdf) · [DOCX](docs/Fusion_ECHO_Vision_Project_Report.docx) |
| Presentation deck | [PPTX](docs/ECHO_Vision_180_3D_Presentation.pptx) |
| Demo video | [MP4](media/01_ECHO_Vision.mp4) |
| Architecture, circuit and setup | [Technical guide](docs/TECHNICAL_GUIDE.md) |
| Testing and results | [Verification](docs/VALIDATION.md) |
| STRiDE evidence mapping | [Rubric checklist](docs/STRIDE.md) |
| Historical working files and experiments | [archive/](archive/) |

## Prototype photographs

Original bench demonstration photographs reproduced from the final project report (Figures 3.2, 3.3, 4.1 and 4.2).

| Assembled prototype and dashboard | Hardware interconnections |
| --- | --- |
| ![Assembled prototype and live dashboard](media/photos/assembled-prototype.jpg) | ![Overhead wiring view](media/photos/hardware-wiring.jpg) |

| Scan position 1 | Scan position 2 |
| --- | --- |
| ![Prototype at first scan position](media/photos/scan-position-1.jpg) | ![Prototype at second scan position](media/photos/scan-position-2.jpg) |

## Circuit and system diagrams

![ECHO VISION system architecture](docs/diagrams/system-architecture.png)

![Signal-level wiring circuit](docs/diagrams/circuit-diagram.png)

The diagrams document the intended design; photos show the team’s assembled bench prototype, not calibrated performance measurements.

## Live architecture

```mermaid
flowchart LR
    U[HC-SR04 ultrasonic sensor] --> E[ESP32 echo timing and range]
    E --> D[Angular bins]
    E --> M[ULN2003 motor driver]
    M --> S[28BYJ-48 stepper]
    S --> U
    D --> W[ESP32 local HTTP service]
    W <--> B[Browser radar / perspective view]
```

## Hardware and software

- ESP32 DevKit; HC-SR04 ultrasonic module; 28BYJ-48 geared stepper; ULN2003 driver.
- Breadboard, jumpers, suitable regulated supplies, common ground and ECHO level conversion.
- Arduino IDE with ESP32 board support; C/C++, built-in WiFi and WebServer libraries; HTML/CSS/JavaScript.

## Run the live prototype

1. Read the [wiring and safety guide](docs/TECHNICAL_GUIDE.md) and verify the hardware before applying power.
2. Open `firmware/ECHO_3D_Live/ECHO_3D_Live.ino` in Arduino IDE. Select the correct ESP32 board and USB port, compile and upload.
3. Open the serial monitor at 115200 baud to see the local IP. Connect your computer to the prototype's `ECHO-VISION` access point (the original sketch contains a demonstration passphrase; change it for non-lab use).
4. Visit `http://192.168.4.1/` (or the printed IP), then Start, Stop, Clear and switch the perspective controls. No internet is required.
5. With no electronics, open `web/index.html` for the original illustrative presentation preview. It does not collect live sensor readings.

## What the system measures

Distance is computed from echo time: d (cm) ≈ 0.0343 × t (µs) / 2. The firmware uses 2,048 nominal half-steps per half-sweep and 91 nominal angular bins. No absolute angle sensor or height measurement is present. The perspective view depicts planar returns and illustrative clusters; it must not be represented as a measured 3D room.

## Team

V Gokulbalaji, V R Gowtham Karthik, S Deepak, M Giri Ram Kumar and A R Suresh Krishna. Faculty mentor: Dr. Saranya R.

## Development history and next steps

The final sketch is the recommended demonstration build. Older firmware, serial/web dashboard prototypes and camera/IMU experiments are archived separately (not validated features of the final scanner). Next: repeated reference-distance tests, angle calibration, environmental testing, mechanical enclosure and separate vibration sensing validation.

The STRiDE score and TRL designation remain subject to evaluation by the college. See the [rubric checklist](docs/STRIDE.md) for evidence and outstanding steps.
