// settings page form handling
const settingsPage = (() => {
  const numberFields = [
    "drinkThreshold", "coldWarn", "warmWarn",
    "platformDist", "mugDetectDist", "drinkFullDist", "drinkEmptyDist",
    "reminderInterval", "buzzerDuration"
  ];
  const checkboxFields = ["buzzerEnabled", "ledEnabled"];

  function populate(settings) {
    numberFields.forEach(key => {
      const el = document.getElementById(`set-${key}`);
      if (el) el.value = settings[key];
    });
    checkboxFields.forEach(key => {
      const el = document.getElementById(`set-${key}`);
      if (el) el.checked = settings[key];
    });
  }

  function collect() {
    const settings = {};
    numberFields.forEach(key => {
      const el = document.getElementById(`set-${key}`);
      if (el) settings[key] = parseFloat(el.value);
    });
    checkboxFields.forEach(key => {
      const el = document.getElementById(`set-${key}`);
      if (el) settings[key] = el.checked;
    });
    return settings;
  }

  async function load() {
    try {
      const settings = await api.fetchSettings();
      populate(settings);
    } catch (e) {
      // fall back to client defaults if esp32 unreachable
      populate(appConfig.defaults);
      toast.error("Failed to load settings from device");
    }
  }

  async function save() {
    try {
      const settings = collect();
      await api.saveSettings(settings);
      toast.success("Settings saved");
    } catch (e) {
      toast.error("Failed to save settings");
    }
  }

  function init() {
    document.getElementById("saveSettings").addEventListener("click", save);
    load();
  }

  return { init, load };
})();
