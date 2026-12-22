ECHO VISION AI — original room dashboard with local camera AI

1. Keep Mac on normal internet Wi-Fi. Extract this folder in Downloads.
2. In Terminal: cd ~/Downloads/ECHO-Vision-AI
   npm install
   npm run setup
   Wait for AI MODELS READY (downloads pose and object models once).
3. Stop the old ECHO server (Ctrl+C in its Terminal). Run node server.mjs here.
4. Connect Mac to ECHO-VISION Wi-Fi (echo2026). Open http://localhost:5173/ in Chrome.
5. Click Connect ESP32 Wi-Fi, then Start live camera AI. Allow camera access.
6. 05/Object vision: live object labels, camera box overlay, cyan image edges on illustrative 3D planes.
   04/Human tracking: estimated 3D body pose; stand back in good light.
   01/02/03: real sonar range, manually aimed and captured angular samples, coarse mesh.
No firmware change. Do not connect motors to the previously unstable power circuit.

Object labels are AI guesses, not sonar classifications; only trained categories are recognized.
Camera outlines are 2D features displayed on approximate planes; depth and thickness are illustrative.
Camera and sonar coordinates are independent, not calibrated or fused. Not a rescue-ready device.
Models and dependencies must be downloaded on Mac; not included in this ZIP. Source syntax and server routes checked; browser AI and physical sensors not tested here.
