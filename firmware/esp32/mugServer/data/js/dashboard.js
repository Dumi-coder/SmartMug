// dashboard card rendering and live updates
const dashboard = (() => {
  const els = {
    tempValue: document.getElementById("tempValue"),
    tempHumidity: document.getElementById("tempHumidity"),
    tempRate: document.getElementById("tempRate"),
    drinkType: document.getElementById("drinkType"),
    initialTemp: document.getElementById("initialTemp"),
    mugStatus: document.getElementById("mugStatus"),
    distValue: document.getElementById("distValue"),
    levelValue: document.getElementById("levelValue"),
    levelDist: document.getElementById("levelDist"),
    levelFill: document.getElementById("levelFill"),
    predictValue: document.getElementById("predictValue"),
    predictDetail: document.getElementById("predictDetail"),
    systemBadge: document.getElementById("systemBadge"),
    grid: document.querySelector(".bento-grid")
  };

  function formatRate(rate) {
    if (rate === 0 || isNaN(rate)) return "Stable";
    const dir = rate > 0 ? "+" : "";
    return `${dir}${rate.toFixed(2)} deg/min`;
  }

  function formatPrediction(mins, drinkType) {
    if (mins < 0 || drinkType === "none") {
      return { value: "No alerts", detail: "Place a drink to start tracking" };
    }
    if (mins === 0) {
      return { value: "Warning!", detail: "Drink has reached undesired temperature" };
    }
    return {
      value: `~${mins} min`,
      detail: `Until ${drinkType === "cold" ? "too warm" : "too cold"}`
    };
  }

  function getLevelColor(level) {
    if (level > 60) return "var(--accent)";
    if (level > 25) return "var(--yellow)";
    return "var(--red)";
  }

  function update(data) {
    // system on/off badge
    const isOn = data.systemOn !== false;
    els.systemBadge.textContent = isOn ? "ON" : "OFF";
    els.systemBadge.classList.toggle("on", isOn);
    els.grid.classList.toggle("system-off", !isOn);

    // temperature
    els.tempValue.textContent = data.temp >= 0 ? `${data.temp.toFixed(1)}°C` : "N/A";
    els.tempHumidity.textContent = `Humidity: ${data.humidity >= 0 ? data.humidity.toFixed(0) + "%" : "N/A"}`;
    els.tempRate.textContent = `Rate: ${formatRate(data.tempRate)}`;

    // drink type
    const typeLabel = data.drinkType.charAt(0).toUpperCase() + data.drinkType.slice(1);
    els.drinkType.textContent = typeLabel;
    els.drinkType.className = `card-value type-${data.drinkType}`;
    els.initialTemp.textContent = data.mugStatus !== "absent"
      ? `Initial: ${data.initialTemp.toFixed(1)}°C`
      : "Initial: --";

    // mug status
    const statusLabel = data.mugStatus.charAt(0).toUpperCase() + data.mugStatus.slice(1);
    els.mugStatus.textContent = statusLabel;
    els.mugStatus.className = `card-value status-${data.mugStatus}`;
    els.distValue.textContent = `Distance: ${data.distance.toFixed(1)} cm`;

    // drink level
    els.levelValue.textContent = `${data.drinkLevel}%`;
    els.levelDist.textContent = `Sensor: ${data.distance.toFixed(1)} cm`;
    els.levelFill.style.width = `${data.drinkLevel}%`;
    els.levelFill.style.background = getLevelColor(data.drinkLevel);

    // prediction
    const pred = formatPrediction(data.predictMins, data.drinkType);
    els.predictValue.textContent = pred.value;
    els.predictDetail.textContent = pred.detail;
  }

  return { update };
})();
