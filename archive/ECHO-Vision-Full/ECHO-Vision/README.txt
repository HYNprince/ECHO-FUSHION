ECHO VISION / FUSION 2026 — MAC FIRST

1. Unzip ECHO-Vision into Downloads. Open Terminal:
   cd ~/Downloads/ECHO-Vision
   node server.mjs
   Open Chrome: http://localhost:5173
   Internet needed for CDN Three.js, MediaPipe and pose model. No npm install required.
2. Human vision: click Start live camera; allow permission; stand far enough back that the whole body fits. One estimated pose avatar, not a measured body surface. Drag to orbit, scroll to zoom. Demo mode returns to simulation.
3. Spatial scan (simulation): click Start scan, wait for completion, Save reference, toggle Demo obstacle ON, Start scan again. Changed returns should appear orange/blue. Top radar and First person (WASD + drag) use this same map. Synthetic room is only shown in simulation. Export JSON and Import work with scan data.
4. Vibration (simulation): wait for five samples, Set baseline, toggle Demo vibration HIGH. Deviation should appear. Export report saves JSON. No medical or safety certification; only a demonstration of deviations.
5. Later: ESP32 on Mac, USB data cable; choose ESP32 Dev Module + actual USB port in Arduino IDE. Upload firmware/Board_Test/Board_Test.ino. Serial Monitor at 115200. Then wire HC-SR04 and upload Distance_Test.ino. Close monitor before browser USB connection. Only use Chrome or another Web Serial browser.
6. Full firmware: Arduino Library Manager: ESP32Servo, Adafruit MPU6050, Adafruit Unified Sensor (also Adafruit BusIO dependency). Open firmware/ECHO_Full/ECHO_Full.ino. Upload only after full wiring is checked. Before applying power, mark scanner heading zero. No homing switch; return to software zero only. Verify motor direction and tilt signs; adjust STEPS_PER_REV and tilt angle as needed. Stop and disconnect power if wires twist or mechanism jams.

WIRING (standard ESP32 WROOM 30-pin only; match labels)
- Unplug USB and motor charger before wiring. HC-SR04 VCC -> board VIN/5V if USB-powered board exposes 5V; GND -> GND; TRIG -> GPIO25; ECHO -> 1k resistor -> junction -> GPIO26; junction -> 2k resistor -> GND. NEVER direct Echo to GPIO.
- ULN2003 IN1..IN4 -> GPIO16,17,18,19. 5V stepper plugs into driver. Driver VCC -> regulated external 5V, GND -> external GND and ESP32 GND.
- SG90 signal -> GPIO23, red -> external 5V, brown/black -> external GND. 470uF capacitor across external motor rail (correct polarity). Use regulated 5V supply, preferably 3A. Do not connect external 5V to Mac USB 5V or ESP32 VIN when USB connected. Common ground only. Never power motors from 3.3V.
- GY-521 MPU6050: VCC -> 3.3V, GND -> GND, SDA -> GPIO21, SCL -> GPIO22. Mount firmly on demo machine, away from scanner motor. Do not touch moving machinery.
- After upload, close Serial Monitor; browser Connect ESP32 USB; select device. SCAN and STOP are sent via serial. Full scan is 72 directions, each 3 pings. No echo = unknown. Compare only same position and orientation. Sensor/camera coordinate systems are not aligned; live human view and scan are separate.

STATUS: frontend and firmware provided for prototype. JS syntax checked; actual camera, USB, motor calibration, firmware compilation and physical hardware must be tested on Mac. This is Mac/localhost only for now; phone networking is a later step. No automatic full room reconstruction or true body geometry.
