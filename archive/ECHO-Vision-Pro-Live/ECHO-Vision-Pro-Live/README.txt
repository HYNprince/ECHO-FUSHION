ECHO VISION PRO LIVE — Original immersive UI, patched for installed ECHO_VISION_DEMO firmware.
1. Keep both sensors wired and motors disconnected. No Arduino upload needed.
2. While Mac has internet, extract ZIP, open Terminal:
   cd ~/Downloads/ECHO-Vision-Pro-Live
   npm install
3. Stop original localhost:5173 server (Ctrl+C in original terminal).
4. Connect Mac Wi-Fi to ECHO-VISION (echo2026), stay connected despite no internet.
5. node server.mjs
6. Open http://localhost:5173/ in Chrome or Brave. Click Connect ESP32 Wi-Fi.
7. 3D overview and Radar show current echo at manually specified direction. Start scan; physically aim at azimuth/elevation, wait for fresh readings and click Capture measured point. Aim next angle, repeat. Scan 2+ tilt rows for surface patches. Stop to finish; export JSON.
8. Demo room restores the original synthetic environment and sample scanner. It is NOT your actual room. Human tracking uses the original separate camera pose estimator, which requires internet to load its AI assets; not sonar-based object recognition.
Real distance only; angles manually supplied. Mesh is a conservative interpolation of neighbouring captured points; no classification, hidden surfaces or complete room reconstruction. The sonar beam is broad. Keep origin fixed and MPU6050 stationary on machine when monitoring it. Do not connect motors through the previously unstable shared supply.
