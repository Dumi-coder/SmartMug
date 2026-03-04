// toast notification system
const toast = (() => {
  const container = document.getElementById("toast-container");

  function show(message, type, duration) {
    const el = document.createElement("div");
    el.className = `toast toast-${type}`;
    el.textContent = message;
    container.appendChild(el);

    setTimeout(() => {
      el.classList.add("removing");
      el.addEventListener("animationend", () => el.remove());
    }, duration || appConfig.toastDuration);
  }

  return {
    info: (msg) => show(msg, "info"),
    warn: (msg) => show(msg, "warn"),
    success: (msg) => show(msg, "success"),
    error: (msg) => show(msg, "error")
  };
})();
