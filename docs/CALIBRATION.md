# Calibration and hardware bring-up

## 1. Verify the tilt-only build first

Set `TG_ENABLE_SOIL 0`, LCD and Telegram off. Upload, open Serial Monitor at 115200 baud, New Line. Check `WHO_AM_I` and I2C address. The direct driver accepts 0x68 and 0x70, probing addresses 0x68/0x69. If not detected, disconnect power, check 3.3 V, common ground, SDA21/SCL22, and run the I2C scanner. A module reporting 0x70 may be MPU6500-compatible even if sold as MPU6050. Verify actual hardware.

Firmly attach the IMU to a small stake or test board. In its independently established stable reference position send `BASELINE`. Keep it stationary for the 200 samples (~2 seconds); if rejected due to motion or I2C error, retry. Then send `STATUS` and record vector and ID. Test at known angles using a protractor or fixed-angle jig. Return to baseline. Reboot with the sensor tilted: the reference should remain unchanged. Do not re-zero to hide detected motion. If the module is replaced or moved on its stake, deliberately recalibrate under controlled conditions.

Tilt uses normalized acceleration and rejects samples with magnitude outside 0.85–1.15 g or angular speed >20°/s. This may reject actual motion; it is intended for static/slow demonstration. It cannot distinguish all vibration or linear acceleration. The 60-second net orientation rate becomes available after a continuous window. Use slow, known test motion and note filter lag.

## 2. Verify the soil sensor before capture

Enable soil in Config.h and re-upload. Default FAULT until both references are valid. In earlier testing ADC was repeatedly 0; no replacement reading was supplied. Zero is not a valid dry reference. Unplug USB before moving wires. Check the actual pin labels, power, common ground, continuity and ADC voltage using a multimeter. Disconnect AOUT and use a known safe voltage source or a divider (two equal resistors from 3.3 V to GND with midpoint on GPIO34) to check the ADC. Never feed a 5 V source to GPIO34. Reconnect sensor with power off. If ADC stays near 0 or 4095, troubleshoot before calibrating. A floating ADC is not diagnostic by itself.

## 3. Dry and wet endpoints

Use the same soil type and packing, identical insertion depth, and similar temperature. Keep the probe's exposed electronics dry. Wait until readings settle, record at least five values; then send `DRY` to save a fresh averaged reading. Prepare uniformly moist soil, not standing water, repeat, send `WET`. `STATUS` displays the stored D and W. Use CLEAR only if a full new calibration is needed; it erases tilt as well. If an endpoint is rejected due to old references, record all values, clear, and repeat all calibration steps. Check intermediate samples and repeat placement to estimate repeatability. The firmware clamps values to 0–100 and rejects an endpoint span under 100 raw counts; do not force a poor calibration.

| Record | Actual value |
|---|---|
| Soil type / temperature / insertion depth | |
| Dry raw values (five) | |
| Saved D | |
| Wet raw values (five) | |
| Saved W | |
| IMU address and WHO_AM_I | |
| Baseline vector | |
| Stationary tilt mean, range and duration | |
| Tested angles / errors | |

## 4. Integrate LCD and network

Only after local tests pass, wire the level-shifted LCD and run scanner. Enable LCD and confirm both devices work. Then add Telegram as described in TELEGRAM.md. Local monitoring must be re-tested with router unplugged. No public siren or official alerting is part of this bench procedure.
