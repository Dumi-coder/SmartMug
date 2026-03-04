#ifndef CONFIG_H
#define CONFIG_H

// wifi credentials
#define WIFI_SSID "Bimsara’s iPhone Xs"
#define WIFI_PASS "11112222"

// web server port
#define HTTP_PORT 80

// sensor pins
#define DHT_PIN 4
#define DHT_TYPE DHT11
#define TRIG_PIN 26
#define ECHO_PIN 19

// output pins
#define BUZZER_PIN 25
#define RED_LED_PIN 14
#define GREEN_LED_PIN 27

// push button (active low with internal pullup)
#define BTN_PIN 33
#define BTN_DEBOUNCE_MS 250

// timing (ms)
#define SENSOR_INTERVAL 300

// defaults: temperature (celsius)
#define DEF_DRINK_THRESHOLD 30.0
#define DEF_COLD_WARN 20.0
#define DEF_WARM_WARN 50.0

// defaults: distance (cm)
#define DEF_PLATFORM_DIST 25.0
#define DEF_MUG_DETECT_DIST 20.0
#define DEF_DRINK_FULL_DIST 5.0
#define DEF_DRINK_EMPTY_DIST 18.0

// defaults: reminders
#define DEF_REMINDER_INTERVAL 60
#define DEF_BUZZER_ENABLED true
#define DEF_LED_ENABLED true
#define DEF_BUZZER_DURATION 2000

#endif
