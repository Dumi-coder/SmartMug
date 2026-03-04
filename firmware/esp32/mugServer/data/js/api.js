// http polling api layer
const api = (() => {
  let connected = false;
  let dataTimer = null;
  let reminderTimer = null;
  let onDataCallback = null;
  let onReminderCallback = null;
  let onConnectionChange = null;

  async function pollData() {
    try {
      const res = await fetch(`${appConfig.baseUrl}/api/data`);
      const data = await res.json();
      if (!connected) {
        connected = true;
        if (onConnectionChange) onConnectionChange(true);
      }
      if (onDataCallback) onDataCallback(data);
    } catch (e) {
      if (connected) {
        connected = false;
        if (onConnectionChange) onConnectionChange(false);
      }
    }
  }

  async function pollReminders() {
    try {
      const res = await fetch(`${appConfig.baseUrl}/api/reminders`);
      const msgs = await res.json();
      if (onReminderCallback) {
        msgs.forEach(msg => onReminderCallback(msg));
      }
    } catch (e) {
      // skip on error
    }
  }

  function connect() {
    pollData();
    pollReminders();
    dataTimer = setInterval(pollData, appConfig.pollInterval);
    reminderTimer = setInterval(pollReminders, appConfig.reminderPollInterval);
  }

  async function fetchSettings() {
    const res = await fetch(`${appConfig.baseUrl}/api/settings`);
    return res.json();
  }

  async function saveSettings(settings) {
    const res = await fetch(`${appConfig.baseUrl}/api/settings`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(settings)
    });
    return res.json();
  }

  return {
    connect,
    fetchSettings,
    saveSettings,
    get isConnected() { return connected; },
    onData(cb) { onDataCallback = cb; },
    onReminder(cb) { onReminderCallback = cb; },
    onConnection(cb) { onConnectionChange = cb; }
  };
})();
