// main app entry point
const app = (() => {
  const navLinks = document.querySelectorAll(".nav-link");
  const pages = document.querySelectorAll(".page");
  const statusDot = document.querySelector(".status-dot");
  const statusText = document.querySelector(".status-text");

  function switchPage(pageName) {
    navLinks.forEach(link => {
      link.classList.toggle("active", link.dataset.page === pageName);
    });
    pages.forEach(page => {
      page.classList.toggle("active", page.id === `${pageName}-page`);
    });
    if (pageName === "settings") settingsPage.load();
  }

  function init() {
    navLinks.forEach(link => {
      link.addEventListener("click", (e) => {
        e.preventDefault();
        switchPage(link.dataset.page);
      });
    });

    api.onConnection((isConnected) => {
      statusDot.classList.toggle("connected", isConnected);
      statusText.textContent = isConnected ? "Connected" : "Disconnected";
    });

    api.onData((data) => {
      dashboard.update(data);
    });

    api.onReminder((message) => {
      toast.warn(message);
    });

    api.connect();
    settingsPage.init();
  }

  return { init };
})();

document.addEventListener("DOMContentLoaded", app.init);
