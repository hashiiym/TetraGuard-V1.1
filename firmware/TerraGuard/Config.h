#pragma once
// TerraGuard v1.1: classic ESP32-WROOM 30-pin prototype.
#define TG_ENABLE_SOIL 1      // 0 = explicit tilt-only bench mode
#define TG_ENABLE_LCD 0       // set 1 only after safe I2C wiring
#define TG_ENABLE_TELEGRAM 0  // set 1 after creating Secrets.h
#define TG_LCD_ADDRESS 0x27
#define TG_BUZZER_ACTIVE_HIGH 1
namespace cfg {
constexpr int RED=5, YELLOW=19, GREEN=18, BUZZER=23, SOIL=34, SDA=21, SCL=22;
constexpr unsigned SAMPLE_MS=1000, CREEP_WINDOW_MS=60000;
constexpr unsigned ALERT_REPEAT_MS=60000, RETRY_MS=15000;
constexpr int BASELINE_SAMPLES=200, MIN_ADC_SPAN=100;
constexpr float MOIST_WARN=70, MOIST_HIGH=85, TILT_WARN=5, TILT_CRIT=10, CREEP_WARN=0.5f;
constexpr float FILTER_ALPHA=0.35f;
constexpr unsigned WARN_SAMPLES=2, RECOVERY_SAMPLES=3;
constexpr char NODE_ID[]="TG-NODE-01";
}
