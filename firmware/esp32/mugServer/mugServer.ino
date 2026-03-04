#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <DHT.h>
#include "config.h"

WebServer server(HTTP_PORT);
Preferences prefs;
DHT dht(DHT_PIN, DHT_TYPE);

// sensor data
struct SensorData {
  float temp = 0;
  float hum = 0;
  float dist = 0;
} sensorData;

// derived state
struct State {
  String drinkType = "none";
  String mugStatus = "absent";
  int drinkLevel = 0;
  float initialTemp = 0;
  bool mugWasPresent = false;
  unsigned long mugPlacedAt = 0;
  unsigned long lastReminder = 0;
  float tempRate = 0;
  int predictMins = -1;
} state;

// configurable thresholds
struct Settings {
  float drinkThreshold;
  float coldWarn;
  float warmWarn;
  float platformDist;
  float mugDetectDist;
  float drinkFullDist;
  float drinkEmptyDist;
  int reminderInterval;
  bool buzzerEnabled;
  bool ledEnabled;
  int buzzerDuration;
} settings;

// temp history for rate prediction
#define TEMP_HISTORY_SIZE 30
float tempHistory[TEMP_HISTORY_SIZE];
unsigned long tempTimestamps[TEMP_HISTORY_SIZE];
int tempHistoryCount = 0;
int tempHistoryHead = 0;

// buzzer timing
bool buzzerActive = false;
unsigned long buzzerStartTime = 0;

// system power toggle
bool systemOn = true;
bool lastBtnState = HIGH;
unsigned long lastBtnPress = 0;

// reminder queue for polling
#define MAX_REMINDERS 5
String reminderQueue[MAX_REMINDERS];
int reminderCount = 0;

// loop timing
unsigned long lastSensorRead = 0;
unsigned long lastProcess = 0;
unsigned long lastTempRecord = 0;

void loadSettings() {
  prefs.begin("smartmug", false);
  settings.drinkThreshold = prefs.getFloat("drinkTh", DEF_DRINK_THRESHOLD);
  settings.coldWarn = prefs.getFloat("coldWn", DEF_COLD_WARN);
  settings.warmWarn = prefs.getFloat("warmWn", DEF_WARM_WARN);
  settings.platformDist = prefs.getFloat("platDist", DEF_PLATFORM_DIST);
  settings.mugDetectDist = prefs.getFloat("mugDist", DEF_MUG_DETECT_DIST);
  settings.drinkFullDist = prefs.getFloat("fullDist", DEF_DRINK_FULL_DIST);
  settings.drinkEmptyDist = prefs.getFloat("emptyDist", DEF_DRINK_EMPTY_DIST);
  settings.reminderInterval = prefs.getInt("remInt", DEF_REMINDER_INTERVAL);
  settings.buzzerEnabled = prefs.getBool("buzEn", DEF_BUZZER_ENABLED);
  settings.ledEnabled = prefs.getBool("ledEn", DEF_LED_ENABLED);
  settings.buzzerDuration = prefs.getInt("buzDur", DEF_BUZZER_DURATION);
  prefs.end();
}

void saveSettings() {
  prefs.begin("smartmug", false);
  prefs.putFloat("drinkTh", settings.drinkThreshold);
  prefs.putFloat("coldWn", settings.coldWarn);
  prefs.putFloat("warmWn", settings.warmWarn);
  prefs.putFloat("platDist", settings.platformDist);
  prefs.putFloat("mugDist", settings.mugDetectDist);
  prefs.putFloat("fullDist", settings.drinkFullDist);
  prefs.putFloat("emptyDist", settings.drinkEmptyDist);
  prefs.putInt("remInt", settings.reminderInterval);
  prefs.putBool("buzEn", settings.buzzerEnabled);
  prefs.putBool("ledEn", settings.ledEnabled);
  prefs.putInt("buzDur", settings.buzzerDuration);
  prefs.end();
}

float measureDist() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 30000);
  Serial.printf("raw_us:%ld\n", dur);
  if (dur == 0) return 0;
  return dur * 0.034 / 2.0;
}

void readSensors() {
  // read ultrasonic first (dht blocks ~250ms and disrupts timing)
  sensorData.dist = measureDist();
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  sensorData.temp = isnan(t) ? -1 : t;
  sensorData.hum = isnan(h) ? -1 : h;
  Serial.printf("t:%.1f h:%.0f d:%.1f\n", sensorData.temp, sensorData.hum, sensorData.dist);
}

bool isMugPresent() {
  return sensorData.dist < settings.mugDetectDist && sensorData.dist > 0;
}

void classifyDrink() {
  if (sensorData.temp <= settings.drinkThreshold) {
    state.drinkType = "cold";
  } else {
    state.drinkType = "hot";
  }
}

void calcDrinkLevel() {
  if (state.mugStatus != "present") {
    state.drinkLevel = 0;
    return;
  }
  float level = (settings.drinkEmptyDist - sensorData.dist) /
                (settings.drinkEmptyDist - settings.drinkFullDist) * 100.0;
  state.drinkLevel = constrain((int)level, 0, 100);
}

void recordTemp() {
  if (millis() - lastTempRecord < 10000) return;
  lastTempRecord = millis();

  int idx = (tempHistoryHead + tempHistoryCount) % TEMP_HISTORY_SIZE;
  if (tempHistoryCount == TEMP_HISTORY_SIZE) {
    tempHistoryHead = (tempHistoryHead + 1) % TEMP_HISTORY_SIZE;
  } else {
    tempHistoryCount++;
  }
  tempHistory[idx] = sensorData.temp;
  tempTimestamps[idx] = millis();
}

void calcTempRate() {
  if (tempHistoryCount < 3) {
    state.tempRate = 0;
    state.predictMins = -1;
    return;
  }

  int oldest = tempHistoryHead;
  int newest = (tempHistoryHead + tempHistoryCount - 1) % TEMP_HISTORY_SIZE;
  float dTemp = tempHistory[newest] - tempHistory[oldest];
  float dTime = (tempTimestamps[newest] - tempTimestamps[oldest]) / 60000.0;

  if (dTime < 0.1) {
    state.tempRate = 0;
    state.predictMins = -1;
    return;
  }

  state.tempRate = dTemp / dTime;

  // predict minutes until warning threshold
  if (state.drinkType == "cold" && state.tempRate > 0) {
    float remaining = settings.coldWarn - sensorData.temp;
    state.predictMins = (remaining > 0) ? (int)(remaining / state.tempRate) : 0;
  } else if (state.drinkType == "hot" && state.tempRate < 0) {
    float remaining = sensorData.temp - settings.warmWarn;
    state.predictMins = (remaining > 0) ? (int)(remaining / abs(state.tempRate)) : 0;
  } else {
    state.predictMins = -1;
  }
}

void processData() {
  bool mugNow = isMugPresent();

  if (mugNow && !state.mugWasPresent) {
    state.mugStatus = "present";
    state.mugPlacedAt = millis();
    state.initialTemp = sensorData.temp;
    state.lastReminder = 0;
    tempHistoryCount = 0;
    tempHistoryHead = 0;
    classifyDrink();
  } else if (!mugNow && state.mugWasPresent) {
    state.mugStatus = "absent";
    state.drinkType = "none";
    state.drinkLevel = 0;
    state.predictMins = -1;
  } else if (mugNow) {
    state.mugStatus = "present";
  }

  state.mugWasPresent = mugNow;

  if (state.mugStatus == "present") {
    classifyDrink();
    calcDrinkLevel();
    recordTemp();
    calcTempRate();
  }
}

String buildReminderMessage() {
  if (state.drinkType == "cold" && sensorData.temp >= settings.coldWarn) {
    return "your cold drink is getting warm! current: " + String(sensorData.temp, 1) + " c";
  }
  if (state.drinkType == "hot" && sensorData.temp <= settings.warmWarn) {
    return "your hot drink is cooling down! current: " + String(sensorData.temp, 1) + " c";
  }
  if (state.drinkLevel > 0 && state.drinkLevel < 20) {
    return "drink is almost empty! level: " + String(state.drinkLevel) + "%";
  }
  if (state.predictMins > 0 && state.predictMins < 10) {
    return "drink will reach undesired temp in ~" + String(state.predictMins) + " min";
  }
  return "";
}

void pushReminder(String msg) {
  if (reminderCount < MAX_REMINDERS) {
    reminderQueue[reminderCount++] = msg;
  }
}

void checkReminders() {
  if (state.mugStatus != "present") return;

  unsigned long now = millis();
  if (now - state.lastReminder < (unsigned long)settings.reminderInterval * 1000) return;

  String msg = buildReminderMessage();
  if (msg.length() == 0) return;

  state.lastReminder = now;
  pushReminder(msg);

  if (settings.buzzerEnabled) {
    buzzerActive = true;
    buzzerStartTime = now;
  }
}

void updateOutputs() {
  bool warnState = false;
  if (state.mugStatus == "present") {
    if (state.drinkType == "cold" && sensorData.temp >= settings.coldWarn) warnState = true;
    if (state.drinkType == "hot" && sensorData.temp <= settings.warmWarn) warnState = true;
  }

  digitalWrite(BUZZER_PIN, (buzzerActive && settings.buzzerEnabled) ? HIGH : LOW);
  digitalWrite(RED_LED_PIN, (warnState && settings.ledEnabled) ? HIGH : LOW);
  digitalWrite(GREEN_LED_PIN, (state.mugStatus == "present" && !warnState && settings.ledEnabled) ? HIGH : LOW);

  if (buzzerActive && millis() - buzzerStartTime > (unsigned long)settings.buzzerDuration) {
    buzzerActive = false;
  }
}

void handleButton() {
  bool reading = digitalRead(BTN_PIN);
  if (reading == LOW && lastBtnState == HIGH &&
      millis() - lastBtnPress > BTN_DEBOUNCE_MS) {
    systemOn = !systemOn;
    lastBtnPress = millis();
    Serial.printf("system %s\n", systemOn ? "on" : "off");
    if (!systemOn) {
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(RED_LED_PIN, LOW);
      digitalWrite(GREEN_LED_PIN, LOW);
      buzzerActive = false;
    }
  }
  lastBtnState = reading;
}

String getDataJson() {
  JsonDocument doc;
  doc["temp"] = sensorData.temp;
  doc["humidity"] = sensorData.hum;
  doc["distance"] = sensorData.dist;
  doc["drinkType"] = state.drinkType;
  doc["mugStatus"] = state.mugStatus;
  doc["drinkLevel"] = state.drinkLevel;
  doc["tempRate"] = state.tempRate;
  doc["predictMins"] = state.predictMins;
  doc["initialTemp"] = state.initialTemp;
  doc["systemOn"] = systemOn;
  String json;
  serializeJson(doc, json);
  return json;
}

String getSettingsJson() {
  JsonDocument doc;
  doc["drinkThreshold"] = settings.drinkThreshold;
  doc["coldWarn"] = settings.coldWarn;
  doc["warmWarn"] = settings.warmWarn;
  doc["platformDist"] = settings.platformDist;
  doc["mugDetectDist"] = settings.mugDetectDist;
  doc["drinkFullDist"] = settings.drinkFullDist;
  doc["drinkEmptyDist"] = settings.drinkEmptyDist;
  doc["reminderInterval"] = settings.reminderInterval;
  doc["buzzerEnabled"] = settings.buzzerEnabled;
  doc["ledEnabled"] = settings.ledEnabled;
  doc["buzzerDuration"] = settings.buzzerDuration;
  String json;
  serializeJson(doc, json);
  return json;
}

void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

String getContentType(String path) {
  if (path.endsWith(".html")) return "text/html";
  if (path.endsWith(".css")) return "text/css";
  if (path.endsWith(".js")) return "application/javascript";
  if (path.endsWith(".json")) return "application/json";
  return "text/plain";
}

bool serveFile(String path) {
  if (path.endsWith("/")) path += "index.html";
  if (!SPIFFS.exists(path)) return false;
  File f = SPIFFS.open(path, "r");
  server.streamFile(f, getContentType(path));
  f.close();
  return true;
}

void setupServer() {
  // api: sensor data
  server.on("/api/data", HTTP_GET, []() {
    sendCorsHeaders();
    server.send(200, "application/json", getDataJson());
  });

  // api: get settings
  server.on("/api/settings", HTTP_GET, []() {
    sendCorsHeaders();
    server.send(200, "application/json", getSettingsJson());
  });

  // api: update settings
  server.on("/api/settings", HTTP_POST, []() {
    sendCorsHeaders();
    String body = server.arg("plain");
    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
      server.send(400, "application/json", "{\"error\":\"invalid json\"}");
      return;
    }

    if (doc["drinkThreshold"].is<float>()) settings.drinkThreshold = doc["drinkThreshold"];
    if (doc["coldWarn"].is<float>()) settings.coldWarn = doc["coldWarn"];
    if (doc["warmWarn"].is<float>()) settings.warmWarn = doc["warmWarn"];
    if (doc["platformDist"].is<float>()) settings.platformDist = doc["platformDist"];
    if (doc["mugDetectDist"].is<float>()) settings.mugDetectDist = doc["mugDetectDist"];
    if (doc["drinkFullDist"].is<float>()) settings.drinkFullDist = doc["drinkFullDist"];
    if (doc["drinkEmptyDist"].is<float>()) settings.drinkEmptyDist = doc["drinkEmptyDist"];
    if (doc["reminderInterval"].is<int>()) settings.reminderInterval = doc["reminderInterval"];
    if (doc["buzzerEnabled"].is<bool>()) settings.buzzerEnabled = doc["buzzerEnabled"];
    if (doc["ledEnabled"].is<bool>()) settings.ledEnabled = doc["ledEnabled"];
    if (doc["buzzerDuration"].is<int>()) settings.buzzerDuration = doc["buzzerDuration"];

    saveSettings();
    server.send(200, "application/json", getSettingsJson());
  });

  // api: poll reminders (returns and clears queue)
  server.on("/api/reminders", HTTP_GET, []() {
    sendCorsHeaders();
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < reminderCount; i++) {
      arr.add(reminderQueue[i]);
    }
    reminderCount = 0;
    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
  });

  // cors preflight
  server.on("/api/settings", HTTP_OPTIONS, []() {
    sendCorsHeaders();
    server.send(200);
  });

  // serve spiffs static files
  server.onNotFound([]() {
    if (!serveFile(server.uri())) {
      server.send(404, "text/plain", "not found");
    }
  });

  server.begin();
  Serial.println("server started");
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  // configure pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  loadSettings();

  if (!SPIFFS.begin(true)) {
    Serial.println("spiffs mount failed");
    return;
  }

  // debug: list spiffs files
  File root = SPIFFS.open("/");
  File file = root.openNextFile();
  Serial.println("spiffs files:");
  while (file) {
    Serial.printf("  %s (%d bytes)\n", file.name(), file.size());
    file = root.openNextFile();
  }

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("connecting to wifi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("ip: ");
  Serial.println(WiFi.localIP());

  setupServer();
}

void loop() {
  server.handleClient();
  handleButton();
  unsigned long now = millis();

  if (!systemOn) return;

  // read sensors at interval
  if (now - lastSensorRead >= SENSOR_INTERVAL) {
    readSensors();
    lastSensorRead = now;
  }

  if (now - lastProcess >= 500) {
    processData();
    checkReminders();
    updateOutputs();
    lastProcess = now;
  }
}
