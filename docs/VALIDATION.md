# Validation and results

## Evidence from the final project report

| Scenario | Reported observation | Limitation |
| --- | --- | --- |
| Ultrasonic distance | Example reading of 36 cm | Reference distance not recorded |
| Motor movement | Team confirmed nominal 180° sweep | Exact endpoint angles not measured |
| Local Wi-Fi | Team confirmed browser access | Range and reconnect behavior not measured |
| Integrated scan | Team confirmed moving scanner and changing dashboard values; photographs in report | No repeated trials recorded |
| Spatial preview | Team confirmed display | Single horizontal plane; no true height measurement |
| Vibration/IMU | Future scope | Not validated in final scanner |

## Reproduction test plan (physical tests to be performed)
1. Align sensor manually and verify the scanner base is stable.
2. Test known reference distances at 20, 50, 100 and 150 cm using a ruler/measure. Record five repeats, valid-return rate and absolute error.
3. Calibrate start/end angles with a protractor; record direction reversals and drift over five sweeps.
4. Confirm the dashboard connects, Start changes the scan state, Stop releases outputs, Clear zeros bins, and no-echo results are displayed as unknown.
5. Verify after a safe restart that the dashboard is reachable and the physical start direction is aligned.
6. Record test date, firmware version, environment, observations and photographs. Keep failed tests as well as successes.

## Verification of this repository
Run `python3 tests/check_sources.py` with Node.js installed for source-structure and JavaScript syntax checks. This is not a firmware compilation or physical validation; Arduino IDE and the actual hardware are required for that.
