# Bench verification matrix

Record actual values and evidence. No physical checks below are marked as passed. Test only on a stable tabletop, not a hazardous slope. Start with optional features disabled.

| Test | Expected behavior | Actual / evidence |
|---|---|---|
| Boot without saved reference | FAULT; no green | Pending |
| IMU probe | Supported ID (0x68 or 0x70), address 0x68/69 | Pending |
| Stationary 5-minute log | Measure noise and drift; compare report target ≤0.10° | Pending |
| Known tilt angles 0°, 3°, 6°, 12° | Compare filtered angle to jig after settling | Pending |
| Slow orientation change over 60 s | Creep appears after window; compare °/min | Pending |
| Reboot with tilt | Baseline persists, tilt does not reset | Pending |
| Soil disconnected / rail | Check ADC; rail invalid causes fault (open wire may float) | Pending |
| Dry/wet endpoints and midpoint | 0/100 index at references, plausible midpoint | Pending |
| High moisture and low tilt | WARNING, not undefined | Pending |
| High moisture and tilt ≥5° | CRITICAL on qualifying filtered sample | Pending |
| IMU disconnect | Fault unless previous critical held; no false green | Pending |
| Warning persistence | Two consecutive qualifying samples from NORMAL | Pending |
| Recovery | Three consecutive lower valid classifications | Pending |
| LCD enabled | Both I2C devices function; 16×2 display | Pending |
| Wi-Fi absent at boot | Local loop and alarm operate; no network wait | Pending |
| Wi-Fi lost during abnormal state | Local outputs continue; latest state sent after restoration | Pending |
| TLS/credentials invalid | Send fails, local operation unaffected | Pending |
| Telegram normal/warn/critical/recovery | Record time of threshold detection, API acceptance, phone receipt separately | Pending |

Host checks: `g++ -std=c++11 -Wall -Wextra -pedantic tests/risk_test.cpp -o /tmp/tg-test && /tmp/tg-test`. Host pure math/logic passed during preparation. ESP32 target build and physical tests not executed. The firmware is not a certified safety controller; no claim of one-second real-world alarm, zero missed warnings, or independent hardware-level fail-safe.
