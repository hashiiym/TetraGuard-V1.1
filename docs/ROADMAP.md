# Engineering roadmap

The supplied report defines four layers and four phases. Preserve the existing LED/buzzer/ADC/I2C pins and make the next increments independently testable. All field and AI components below are **planned**, not included as working firmware.

| Phase | Build order | Exit evidence |
|---|---|---|
| 1: Core | Finish tilt measurement on fixed stake; reproduce stationary tests; integrate state logic | Actual angle/error log; report's ≤0.10° noise is a target to reproduce, not a new result |
| 2: Enhanced node | Replace/troubleshoot soil sensor; capture D/W; enable LCD; enable Telegram; test offline | Repeatable readings, no I2C contention, offline local alarm, measured notification latency (report target <3 s) |
| 3A: Radio | Two ESP32 + correctly rated RFM95 modules, antennas, packet sequence IDs, node IDs and simulated village receiver | Measure packet delivery and latency; report target >98% under defined test conditions, no promised range |
| 3B: Extra sensing | Tipping-bucket rain gauge; pressure sensor with calibrated signal conditioning; battery telemetry | Bench-calibrated mm/tip, mm/h, kPa, voltage; log sensor faults and uncertainty |
| 3C: Power | Measure actual current first; design protected solar/battery supply, regulator and load sharing; test blackout and brownout | Power budget, runtime and restart tests; no automatic baseline reset; verify real monitoring gaps |
| 4A: Data | Gateway -> authenticated ingestion -> database/dashboard; timestamp, sequence, quality flags and 40-day aggregate history | End-to-end logs; distinguish measured and missing data; replay tests |
| 4B: AI | Build labeled data and baseline model, train/validate on separated events/sites, quantize TinyML only after evaluation | False positives/negatives, calibration, memory, latency; no fabricated failure probabilities |
| 4C: Spatial | DEM preprocessing, validated runout simulations, benchmark physically informed model vs simpler baseline, map uncertainty | Independent held-out scenario validation; synthetic zone-selection tests and manual approval |

## Proposed radio and sensor pin allocation

The report proposes SPI pins 14 (SCK), 12 (MISO), 13 (MOSI), 27 (NSS), 26 (RST), 25 (DIO0); rain GPIO4; pore pressure GPIO35 and battery GPIO32. Existing LED pins 18/19/5 and buzzer 23 conflict with default VSPI, so an explicit custom SPI mapping is needed. GPIO12 is a boot strap on classic ESP32; a radio output pulling it high during reset may prevent boot. Recommended engineering change: verify GPIO33 is available on your board and use it as MISO instead of GPIO12, keeping other proposed pins, with explicit SPI initialization and a boot test. No current pin assignments are changed in v1.1. Verify the GPIO4 rain gauge interface and power-up levels. Use 3.3 V radio power/logic, adequate peak-current supply and an attached antenna rated for the module. Select lawful frequency, power, duty cycle and equipment for India before radio tests; the exact radio SKU and regulatory limits are not established in this repository. Do not assume a 15 km range.

## Power and sensing engineering decisions

Do not connect a nominal 6 V solar panel directly to a TP4056 charger without evaluating its open-circuit voltage, current regulation, input protection and thermal limits. A basic TP4056 is not a solar-aware power-path controller. Use a properly engineered protected Li-ion charging and load-sharing system with an appropriate regulated output; verify charging and loads with a qualified mentor. Deep sleep can miss rapid events and disable alarm operation; start with continuous USB monitoring, then characterize duty cycling only for non-safety bench tests.

A generic differential pressure sensor does not automatically measure true pore-water pressure: select a transducer/range, water-compatible assembly, calibration, isolation and safe ADC conditioning. Do not attach a 4–20 mA or 5 V signal directly to ESP32. Tipping-bucket gauge needs measured mm per tip, contact debounce, time windows and overflow handling. The capacitive probe gives relative moisture, not volumetric soil moisture without independent calibration.

## Future packet contract (example only)

```json
{"version":1,"node_id":"TG-NODE-01","boot_id":"example","seq":42,"timestamp_utc":null,"uptime_ms":42000,"soil_index_pct":null,"tilt_deg":1.2,"creep_deg_min":null,"rain_mm_h":null,"pressure_kpa":null,"battery_v":null,"state":"NORMAL","mode":"TILT_ONLY","quality":{"imu":"ok","soil":"off","creep":"warming"}}
```

Add authenticated messages, replay protection, integrity checks, retries, duplicate suppression, sequence gaps and gateway health. A CRC alone is not authentication. Lost gateway must be a communication fault, not proof of slope failure. Keep local decision logic independent. For the receiver, use LEDs or a low-power bench buzzer initially; only authorized engineers should design real siren equipment. No real evacuation routing or automatic public dispatch. A dashboard could ingest into Supabase and visualize using Next.js and Leaflet, with operator roles, audit trail, and separate synthetic risk overlays. The report's <2 s map latency is a proposed target, not validated. MatDEM/Pix2Pix and TinyML need real data, expertise and site-specific validation; do not start by inventing risk labels from the same arbitrary thresholds and claiming prediction.
