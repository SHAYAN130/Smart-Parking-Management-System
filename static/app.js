"use strict";

const byId = (id) => document.getElementById(id);
let dashboardState = null;
let toastTimeout = 0;

function escapeHtml(value) {
  return String(value ?? "").replace(/[&<>"']/g, (character) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  }[character]));
}

function money(value) {
  return `Rs. ${Number(value || 0).toLocaleString("en-IN")}`;
}

function displayTime(value) {
  if (!value) return "—";
  const parsed = new Date(value);
  return Number.isNaN(parsed.getTime())
    ? "—"
    : parsed.toLocaleString([], {
      month: "short", day: "2-digit", hour: "2-digit", minute: "2-digit"
    });
}

async function requestJson(url, options = {}) {
  const response = await fetch(url, {
    ...options,
    headers: { "Content-Type": "application/json", ...(options.headers || {}) }
  });
  let payload;
  try {
    payload = await response.json();
  } catch {
    throw new Error(`The server returned an invalid response (${response.status}).`);
  }
  if (!response.ok) throw new Error(payload.error || `Request failed (${response.status}).`);
  return payload;
}

function showToast(message, isError = false) {
  const toast = byId("toast");
  toast.textContent = message;
  toast.classList.toggle("error", isError);
  toast.classList.add("show");
  window.clearTimeout(toastTimeout);
  toastTimeout = window.setTimeout(() => toast.classList.remove("show"), 3600);
}

function renderOverview(data) {
  const percentage = data.capacity
    ? Math.round((data.occupied / data.capacity) * 100)
    : 0;
  byId("metric-capacity").textContent = data.capacity;
  byId("metric-available").textContent = data.available;
  byId("metric-occupied").textContent = data.occupied;
  byId("metric-waiting").textContent = data.waiting_count;
  byId("metric-revenue").textContent = money(data.revenue);
  byId("occupancy-percent").textContent = `${percentage}%`;
  byId("occupancy-ring").style.setProperty("--used", `${percentage}%`);
  byId("legend-occupied").textContent = data.occupied;
  byId("legend-available").textContent = data.available;
  byId("legend-total").textContent = data.capacity;
  byId("queue-badge").textContent = data.waiting_count;
  byId("history-revenue").textContent = money(data.revenue);
  byId("first-rate").textContent = data.first_hour_rate;
  byId("additional-rate").textContent = data.additional_hour_rate;
  byId("today-label").textContent = new Date().toLocaleDateString([], {
    weekday: "short", month: "short", day: "numeric", year: "numeric"
  });

  const recent = data.history.slice(0, 4);
  byId("recent-activity").innerHTML = recent.length
    ? recent.map((record) => `
      <div class="activity-row">
        <span class="activity-avatar">${escapeHtml(record.registration.slice(0, 1))}</span>
        <span><b>${escapeHtml(record.registration)} checked out</b><small>${escapeHtml(displayTime(record.exit_time))}</small></span>
        <span class="activity-fee">${escapeHtml(money(record.fee))}</span>
      </div>`).join("")
    : '<div class="empty-inline">No completed parking visits yet.</div>';
}

function renderSpaces(data) {
  byId("space-summary").innerHTML = `
    <span><b>${data.capacity}</b> total spaces</span>
    <span><b>${data.available}</b> available</span>
    <span><b>${data.occupied}</b> occupied</span>`;
  byId("space-grid").innerHTML = data.slots.map((slot) => `
    <article class="space-card ${slot.occupied ? "occupied" : "available"}">
      <div class="space-top"><span>SPACE ${escapeHtml(slot.number)}</span><i></i></div>
      <strong>${slot.occupied ? escapeHtml(slot.registration) : "Available"}</strong>
      <small>${slot.occupied ? "Currently parked" : "Ready to assign"}</small>
    </article>`).join("");
}

function renderVehicles(data) {
  const filter = byId("vehicle-filter").value.trim().toLowerCase();
  const vehicles = data.vehicles.filter((vehicle) =>
    [vehicle.registration, vehicle.owner_name, vehicle.vehicle_type, String(vehicle.slot_number)]
      .some((value) => String(value).toLowerCase().includes(filter)));
  byId("vehicle-count").textContent =
    `${data.occupied} vehicle${data.occupied === 1 ? "" : "s"} currently parked`;
  byId("vehicles-empty").hidden = vehicles.length > 0;
  byId("vehicle-rows").innerHTML = vehicles.map((vehicle) => `
    <tr>
      <td><span class="vehicle-cell"><span>${escapeHtml(vehicle.vehicle_type.slice(0, 1))}</span><strong>${escapeHtml(vehicle.registration)}</strong></span></td>
      <td>${escapeHtml(vehicle.owner_name)}</td>
      <td><span class="type-tag">${escapeHtml(vehicle.vehicle_type)}</span></td>
      <td><span class="space-tag">Space ${escapeHtml(vehicle.slot_number)}</span></td>
      <td>${escapeHtml(displayTime(vehicle.entry_time))}</td>
      <td><button class="checkout-button" data-exit="${escapeHtml(vehicle.registration)}">Check out</button></td>
    </tr>`).join("");
}

function renderQueue(data) {
  byId("queue-summary").textContent =
    `${data.waiting.length} vehicle${data.waiting.length === 1 ? "" : "s"} waiting for a space`;
  byId("queue-empty").hidden = data.waiting.length > 0;
  byId("queue-rows").innerHTML = data.waiting.map((vehicle) => `
    <tr><td><span class="queue-tag">#${escapeHtml(vehicle.position)} · FCFS</span></td>
      <td><strong>${escapeHtml(vehicle.registration)}</strong></td>
      <td>${escapeHtml(vehicle.owner_name)}</td>
      <td><span class="type-tag">${escapeHtml(vehicle.vehicle_type)}</span></td>
      <td>${escapeHtml(displayTime(vehicle.queued_at))}</td></tr>`).join("");
}

function renderHistory(data) {
  const filter = byId("history-filter").value.trim().toLowerCase();
  const records = data.history.filter((record) =>
    [record.registration, record.owner_name, record.vehicle_type]
      .some((value) => String(value).toLowerCase().includes(filter)));
  byId("history-empty").hidden = records.length > 0;
  byId("history-rows").innerHTML = records.map((record) => `
    <tr><td><strong>${escapeHtml(record.registration)}</strong></td>
      <td>${escapeHtml(record.owner_name)}</td><td><span class="type-tag">${escapeHtml(record.vehicle_type)}</span></td>
      <td>Space ${escapeHtml(record.slot_number)}</td><td>${escapeHtml(displayTime(record.entry_time))}</td>
      <td>${escapeHtml(displayTime(record.exit_time))}</td><td>${escapeHtml(record.duration_minutes)} min</td>
      <td><strong>${escapeHtml(money(record.fee))}</strong></td></tr>`).join("");
}

function render(data) {
  dashboardState = data;
  renderOverview(data);
  renderSpaces(data);
  renderVehicles(data);
  renderQueue(data);
  renderHistory(data);
  byId("error-banner").hidden = true;
}

async function refresh(showError = true) {
  try {
    render(await requestJson("/api/state"));
  } catch (error) {
    if (showError) {
      byId("error-banner").textContent = error.message;
      byId("error-banner").hidden = false;
    }
  }
}

document.querySelectorAll(".side-nav .nav-link").forEach((link) => {
  link.addEventListener("click", () => {
    document.querySelectorAll(".side-nav .nav-link")
      .forEach((item) => item.classList.toggle("active", item === link));
  });
});

document.querySelectorAll("[data-focus-form]").forEach((button) => {
  button.addEventListener("click", () => {
    window.location.hash = "vehicles";
    byId("registration-panel").scrollIntoView({ behavior: "smooth", block: "start" });
    byId("vehicle-form").elements.registration.focus({ preventScroll: true });
  });
});

byId("vehicle-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const payload = Object.fromEntries(new FormData(form).entries());
  try {
    const result = await requestJson("/api/vehicles", {
      method: "POST",
      body: JSON.stringify(payload)
    });
    form.reset();
    render(result);
    showToast(result.message);
  } catch (error) {
    showToast(error.message, true);
  }
});

byId("vehicle-rows").addEventListener("click", async (event) => {
  const button = event.target.closest("[data-exit]");
  if (!button) return;
  const registration = button.dataset.exit;
  if (!window.confirm(`Check out ${registration} and calculate its parking fee?`)) return;
  try {
    const result = await requestJson(
      `/api/vehicles/${encodeURIComponent(registration)}/exit`,
      { method: "POST" }
    );
    render(result);
    const receipt = result.receipt;
    showToast(
      `${receipt.registration} exited · ${receipt.duration_minutes} min · ${money(receipt.fee)}`
    );
  } catch (error) {
    showToast(error.message, true);
  }
});

byId("search-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const registration = byId("search-registration").value.trim();
  const resultElement = byId("search-result");
  try {
    const result = await requestJson(
      `/api/search?registration=${encodeURIComponent(registration)}`
    );
    resultElement.hidden = false;
    resultElement.innerHTML = result.found
      ? `<strong>${escapeHtml(result.vehicle.registration)}</strong> is ${escapeHtml(result.status === "parked" ? `parked in space ${result.vehicle.slot_number}` : `waiting at queue position ${result.vehicle.position}`)} · ${escapeHtml(result.vehicle.owner_name)} · ${escapeHtml(result.vehicle.vehicle_type)}`
      : `No active or waiting vehicle found for <strong>${escapeHtml(registration)}</strong>.`;
  } catch (error) {
    resultElement.hidden = false;
    resultElement.textContent = error.message;
  }
});

byId("vehicle-filter").addEventListener("input", () => {
  if (dashboardState) renderVehicles(dashboardState);
});
byId("history-filter").addEventListener("input", () => {
  if (dashboardState) renderHistory(dashboardState);
});

window.addEventListener("hashchange", () => {
  const sectionName = window.location.hash.slice(1);
  if (sectionName) {
    document.querySelectorAll(".side-nav .nav-link").forEach((link) => {
      link.classList.toggle("active", link.dataset.section === sectionName);
    });
  }
});

refresh();
window.setInterval(() => refresh(false), 15000);
