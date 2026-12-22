ECHO VISION — CONTROL CENTRE
1. Extract this ZIP into Downloads.
2. Connect Mac Wi-Fi to ECHO-VISION (echo2026). Stay connected without internet.
3. In Terminal: cd ~/Downloads/ECHO-Control-Centre && node server.mjs
4. Open http://localhost:5180/ in Chrome or Brave. No npm install or Arduino upload.

Uses the existing ECHO_FINAL /data and /control endpoints. Monitoring only; no motor activation. Baseline learning is supported in firmware monitor mode. Set neutral records the reference for tilt alerts. Orientation represents the actual MPU6050 roll/pitch, not a scanned object. Vibration is the firmware's dynamic acceleration estimate, not a frequency spectrum or certified diagnosis. Chip temperature is not machine surface temperature. Data is session-only; export before closing. Incident capture is limited to samples received in the browser. No simulation or internet dependencies.
