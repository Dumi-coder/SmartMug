// client-side configuration
const appConfig = {
  pollInterval: 500,
  reminderPollInterval: 1500,
  toastDuration: 5000,

  // use relative paths since js is served from the same esp32
  get baseUrl() {
    return "";
  },

  // default threshold values (mirrors esp32 config.h)
  defaults: {
    drinkThreshold: 30,
    coldWarn: 20,
    warmWarn: 50,
    platformDist: 25,
    mugDetectDist: 20,
    drinkFullDist: 5,
    drinkEmptyDist: 18,
    reminderInterval: 60,
    buzzerEnabled: true,
    ledEnabled: true,
    buzzerDuration: 2000
  }
};
