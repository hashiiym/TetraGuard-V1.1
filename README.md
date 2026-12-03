# TerraGuard

**An offline-first ESP32 slope-monitoring prototype, evolving toward a multi-node geohazard research platform.**

![release](https://img.shields.io/badge/firmware-v1.1-0d766e) ![platform](https://img.shields.io/badge/platform-ESP32-blue) ![scope](https://img.shields.io/badge/scope-educational%20prototype-orange)

TerraGuard explores how low-cost environmental sensing, embedded decision-making and resilient communications could support localized monitoring of landslide-prone terrain. Rather than relying exclusively on a regional rainfall alert, a local node observes changes in soil moisture and ground inclination, processes readings on-device, and communicates abnormal conditions to a local display and a remote chat.

The long-term concept is inspired by Kerala's KaWaCHaM warning-dissemination framework: multiple slope nodes, an off-grid radio link, downstream demonstration receivers and geospatial analysis. TerraGuard is an independent student project, not affiliated with, certified by or connected to KaWaCHaM or any emergency authority.

> **Safety and scope:** This repository is for controlled educational bench demonstrations only. It cannot predict landslides reliably, issue official warnings, recommend evacuation routes, or establish that a slope is safe. Never install or test on unstable terrain. Certified instruments, site-specific geotechnical evaluation, independent redundancy, regulatory approval and professional validation are required for public life-safety use. A software-controlled GPIO alarm is not a certified hardware fail-safe.

## Contents

- [Current release and architecture](#current-release-and-architecture)
- [Hardware and wiring](#hardware-and-wiring)
- [Quick start](#quick-start)
- [Calibration](#calibration)
- [Decision engine](#decision-engine)
- [LCD and Telegram](#lcd-and-telegram)
- [Verification and roadmap](#verification-and-roadmap)
- [Repository structure](#repository-structure)

## Current release and architecture

| Capability | v1.1 repository | Future work |
|---|---|---|
| Sensing | Capacitive moisture ADC, MPU6050/MPU6500-compatible direct I2C | Rainfall, calibrated pressure, battery telemetry |
| Calibration | Explicit dry/wet and 200-sample gravity-vector baseline; NVS storage | Environmental compensation, independent references |
| Decision logic | Relative moisture, tilt angle, 60-second net orientation rate, sensor fault state | Validated features, trained anomaly model |
| Local output | Three LEDs, active buzzer; optional 16×2 LCD | Independent protected alarm hardware |
| Network | Optional Wi-Fi Telegram send-only notifications, separate task | LoRa, gateway, command acknowledgments, backend |
| Spatial analytics | Not implemented | DEM-based runout research, dashboard, zone simulation |

The report records Phase 1 bench testing with stationary tilt noise ≤0.10°. This is a **reported result**, not a verified result for this newly authored firmware. No original firmware or actual calibration constants were supplied. This is a new implementation, not a patch of the original sketch. The v1.1 code includes the current node and optional Phase 2 modules; it is not a complete v2.0 system.

```mermaid
flowchart TD
    S[Capacitive soil probe] --> A[ESP32: ADC and filtering]
    I[IMU: acceleration and angular velocity] --> A
    C[NVS calibration references] --> A
    A --> D[Deterministic decision engine]
    D --> L[LEDs and buzzer]
    D --> LCD[Optional I2C LCD]
    D --> Q[Latest-state queue]
    Q --> W[Optional Wi-Fi / HTTPS worker]
    W --> T[Telegram private demo chat]
    A -. future .-> R[LoRa gateway]
    R -. future .-> G[Telemetry store and runout research]
    G -. future .-> V[Dashboard and simulated zone receivers]
```

## Hardware and wiring

| Part | Pin(s) on classic 30-pin ESP32 | Notes |
|---|---|---|
| Red LED | GPIO5 | 220 Ω series resistor; boot strap pin, avoid external forced levels |
| Yellow LED | GPIO19 | 220 Ω series resistor |
| Green LED | GPIO18 | 220 Ω series resistor |
| Active buzzer driver | GPIO23 | Driver stage sized for load; default active-high |
| Capacitive soil v1.2 | GPIO34 / ADC1 | Power 3.3 V if supported; common GND; analog output within safe voltage |
| IMU | SDA GPIO21, SCL GPIO22 | 3.3 V I2C, common GND; 0x68 or 0x69 |
| LCD (optional) | SDA GPIO21, SCL GPIO22 | Typical 0x27 or 0x3F; safe bidirectional I2C level translation for 5 V backpack |
| Power | USB | Regulated bench supply; no exposed electronics near wet soil |

Each LED anode connects via its own resistor to the specified GPIO, cathode to GND. Do not connect a 5 V buzzer or relay coil directly to GPIO. Use a suitable transistor/MOSFET or rated driver with a flyback diode for inductive loads; keep supplies and grounds appropriate to the driver. Unplug USB before wiring. GPIO34 is input-only, with no internal pull-up/down; an open ADC wire may float rather than read zero. Rail detection is only a heuristic, not a complete wiring diagnostic.

**LCD:** keep the MPU on the 3.3 V side of a bidirectional I2C level shifter; connect the 5 V backpack on the high side, common ground. Verify pull-ups and address before enabling. Do not use 5 V logic on ESP32 pins. If using the LCD library, install the Frank de Brabander-compatible `LiquidCrystal I2C` library with `init()`, `backlight()` and the three-argument constructor.

## Quick start

1. Extract the repository. Keep the sketch folder and its files together.
2. Open `firmware/TerraGuard/TerraGuard.ino` in Arduino IDE 2.x.
3. Install **esp32 by Espressif Systems** using Boards Manager. Target classic `ESP32 Dev Module` for a generic ESP32-WROOM board (verify actual board variant and port). The previous screenshot showed COM6; your current port may differ.
4. Open `Config.h`. Default: soil enabled, LCD and Telegram disabled. If the soil sensor is not available or you are validating only tilt, explicitly set `TG_ENABLE_SOIL 0`; the output identifies `TILT_ONLY` mode. Do not call tilt-only NORMAL a full system status.
5. Upload. Open Serial Monitor at **115200 baud**, line ending **New Line**. Enter `HELP` or `STATUS`.
6. Follow calibration below. `FAULT` before calibration is intentional. No example calibration values are silently installed.

The base sketch needs only Arduino-ESP32 built-in libraries (Wire, Preferences). It uses a direct register driver so a device reporting `WHO_AM_I=0x70` is supported as an MPU6500-compatible candidate, whereas `0x68` is typical of MPU6050. The I2C address and chip identity register are different concepts. Verify the physical module; a chip ID is not proof of authenticity.

## Calibration

Detailed guide: [docs/CALIBRATION.md](docs/CALIBRATION.md).

| Command | Effect |
|---|---|
| `HELP` | Show commands |
| `STATUS` | Display stored D/W, baseline, chip ID and current reading |
| `BASELINE` | Capture 200 gravity samples while stationary, save reference in ESP32 flash |
| `DRY` | Capture averaged ADC after settling in dry reference soil |
| `WET` | Capture averaged ADC after settling in moist reference soil |
| `CLEAR` | Explicitly erase all calibration references; requires recalibration |

Use identical soil type, packing and insertion depth. Record multiple measurements before sending each capture command. Firmware rejects rail readings and D/W spans below 100 raw counts (engineering guard, not a universal sensor specification). Store the reference values externally as well. Reboot to verify persistence. Never re-zero a mounted node simply because it detects deformation; the baseline is a fixed reference. Recalibrate only during deliberate bench setup or independently confirmed remounting. Calibration can interrupt valid monitoring and is not an operational safety procedure.

## Decision engine

The moisture index maps the measured dry endpoint to 0% and wet endpoint to 100%, in either ADC direction:

`M = clamp(100 × (D − R) / (D − W), 0, 100)`

This is **relative moisture**, not volumetric water content or absolute saturation. A second-level exponential filter smooths the IMU gravity direction. Tilt is the angle between the normalized saved gravity vector and current filtered gravity vector, using `atan2(|a × b|, a · b)`. This avoids Euler-angle wrap problems and measures net inclination, not yaw about gravity or linear ground displacement. Creep is the net change in filtered gravity direction across approximately 60 seconds, expressed in degrees/minute. It is not angular acceleration, and it cannot measure cumulative oscillating motion. Creep is unavailable during the initial window and after invalid IMU data; the instantaneous tilt path remains available.

| State | Prototype rule (priority order) | Local output |
|---|---|---|
| CRITICAL | Valid tilt ≥10° OR valid moisture ≥85% AND tilt ≥5° | Red solid, buzzer continuous |
| FAULT | Required IMU/baseline or enabled moisture invalid | Yellow flashing, brief periodic chirp |
| WARNING | Valid moisture ≥70% OR tilt ≥5° OR valid creep ≥0.5°/min | Yellow solid, 250 ms buzzer pulse every 2 s |
| NORMAL | None of the above | Green solid, buzzer off |

Rules are evaluated on approximately 1-second samples. A warning from NORMAL requires two consecutive samples; recovery or other noncritical transitions require three matching samples. Critical enters immediately on a qualifying **filtered sample**. Faults enter immediately unless already critical; a critical state cannot be cleared by missing data. This can intentionally hold the previous critical state until valid data supports recovery. No separate threshold hysteresis is implemented; persistence reduces but does not eliminate chatter. During baseline capture the tilt reading becomes unavailable; perform calibration only on the bench.

The report's warning table leaves moisture ≥85% with low tilt uncovered; this implementation treats it as WARNING. All thresholds are arbitrary demonstration starting values, not engineering recommendations for actual slopes.

### Example serial output (synthetic)

```text
TG-NODE-01 seq=75 uptime_ms=75000 raw=2250 mv=1750 moisture=50.000 tilt_deg=1.200 creep_deg_min=0.080 state=NORMAL soil=OK imu=OK mode=FUSION
```

`NA` means not available, not zero. Sequence and uptime reset on reboot. No real-time timestamp, 40-day logging, or durable message queue is implemented in v1.1. The ADC millivolt estimate is diagnostic; confirm the signal with a multimeter.

## LCD and Telegram

**LCD:** open the I2C scanner under `firmware/tools/I2CScanner/`, check the addresses, wire the level shifter correctly, install the optional library, set `TG_LCD_ADDRESS` and `TG_ENABLE_LCD 1` in `Config.h`, and re-upload. Example (two 16-character rows):

```text
M:65% T:3.2
WARNING
```

**Telegram:** see [docs/TELEGRAM.md](docs/TELEGRAM.md). Create a private bot via BotFather, get your chat ID, create local `Secrets.h` from the example, supply a verified current CA trust anchor, enable Telegram, then upload. A separate FreeRTOS task handles networking and HTTPS. Local sensing and alarms do not wait for Wi-Fi connection or HTTPS. Latest-state queueing prioritizes current conditions and may drop intermediate transitions during outages; no guaranteed delivery. The bot sends startup/current state, changes, abnormal reminders every 60 seconds and recovery when successful, subject to connectivity, TLS, backoff and API latency. Two-way `/status`, `/acknowledge`, coordinates and siren commands are future work. The code never disables TLS verification.

## Verification and roadmap

- [Bench verification matrix](docs/TEST_PLAN.md) — actual measurement fields, not fabricated results.
- [Engineering roadmap](docs/ROADMAP.md) — phased hardware, LoRa, power, pressure, telemetry, TinyML and runout/dashboard plan.
- [Host tests](tests/risk_test.cpp) — run `g++ -std=c++11 -Wall -Wextra -pedantic tests/risk_test.cpp -o /tmp/tg-test && /tmp/tg-test` on Linux/macOS or equivalent C++ compiler. Tests cover pure math and state rules, not ESP32 peripherals.

**Verification status:** host risk-logic tests passed during repository preparation. No ESP32 toolchain or connected physical board was available, so actual target compilation, LCD compatibility, I2C operation, NVS persistence, fault response, network latency and sensor accuracy remain to be verified. The included GitHub Actions workflow is intended to check compilation of the base and optional-feature build after publishing; it has not run yet.

## Repository structure

```text
TerraGuard/
├── README.md
├── firmware/
│   ├── TerraGuard/
│   │   ├── TerraGuard.ino       # Arduino entry point
│   │   ├── Firmware.cpp        # I2C, ADC, calibration, outputs, LCD, Telegram
│   │   ├── Config.h            # Pins, features, thresholds
│   │   ├── Risk.h              # Testable math and decision state machine
│   │   └── Secrets.example.h   # Private credential template
│   └── tools/I2CScanner/        # I2C diagnostic sketch
├── docs/                        # Calibration, Telegram, test plan, roadmap
├── tests/risk_test.cpp
├── .github/workflows/ci.yml
└── .gitignore
```

## References and attribution

- Project architecture: *TerraGuard – Improved Landslide Early Warning System Technical Report*, supplied by the project owner. Its literature citations and performance claims have not been independently verified here.
- [Arduino-ESP32 ADC documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html)
- [Arduino-ESP32 project](https://github.com/espressif/arduino-esp32)
- [MPU device identity definitions (Linux IIO driver)](https://github.com/torvalds/linux/tree/master/drivers/iio/imu/inv_mpu6050)
- [Telegram Bot API](https://core.telegram.org/bots/api)
- [LiquidCrystal I2C](https://docs.arduino.cc/libraries/liquidcrystal-i2c/)

Repository owner: add your team, institution, project photographs, actual test results and chosen license before publishing. No license has been selected on your behalf.
