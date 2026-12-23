"use strict";

const state = {
  snapshot: null,
  activePage: "dashboard",
  toastTimer: 0
};

const pageTitles = {
  dashboard: "Overview",
  parking: "Parking slots",
  vehicles: "Vehicle management",
  queue: "Waiting queue",
  history: "Parking history",
  settings: "Settings"
};

const byId = (id) => document.getElementById(id);
const escapeHtml = (value) => String(value ?? "").replace(/[&<>"']/g, (char) => ({
  "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
}[char]));
const money = (amount) => `Rs. ${Number(amount || 0).toLocaleString("en-IN")}`;
const displayDate = (value) => {
  if (!value) return "—";
  const date = new Date(value);
  return Number.isNaN(date.getTime()) ? "—" : date.toLocaleString([], {
    year: "numeric", month: "short", day: "2-digit", hour: "2-digit", minute: "2-digit"
  });
};

async function api(path, options = {}) {
  const response = await fetch(path, {
    ...options,
    headers: { "Content-Type": "application/json", ...(options.headers || {}) }
  });
  let payload;
  try {
    payload = await response.json();
  } catch {
    throw new Error(`Server returned an invalid response (${response.status}).`);
  }
  if (!response.ok) throw new Error(payload.error || `Request failed (${response.status}).`);
  return payload;
}

function showToast(message, isError = false) {
  const toast = byId("toast");
  toast.textContent = message;
  toast.classList.toggle("error", isError);
  toast.classList.add("show");
  window.clearTimeout(state.toastTimer);
  state.toastTimer = window.setTimeout(() => toast.classList.remove("show"), 3600);
}

function showPage(name) {
  if (!pageTitles[name]) return;
  state.activePage = name;
  document.querySelectorAll(".page").forEach((page) => page.classList.remove("active"));
  byId(`page-${name}`).classList.add("active");
  document.querySelectorAll(".nav-item").forEach((item) => {
    item.classList.toggle("active", item.dataset.page === name);
  });
  byId("page-title").textContent = pageTitles[name];
}

function renderDashboard(data) {
  const capacity = Number(data.capacity || 0);
  const occupied = Number(data.parkedCount || 0);
  const available = Number(data.availableCount || 0);
  const percent = capacity ? Math.round((occupied / capacity) * 100) : 0;
  byId("metric-capacity").textContent = capacity;
  byId("metric-available").textContent = available;
  byId("metric-parked").textContent = occupied;
  byId("metric-waiting").textContent = data.waitingCount;
  byId("metric-revenue").textContent = money(data.revenue);
  byId("occupancy-percent").textContent = `${percent}%`;
  byId("occupancy-donut").style.setProperty("--used", `${percent}%`);
  byId("legend-occupied").textContent = occupied;
  byId("legend-available").textContent = available;
  byId("legend-total").textContent = capacity;
  byId("nav-queue-count").textContent = data.waitingCount;
  byId("history-revenue").textContent = money(data.revenue);
  byId("today-label").textContent = new Date().toLocaleDateString([], {
    weekday: "short", month: "short", day: "numeric", year: "numeric"
  });

  const recent = (data.history || []).slice(0, 4);
  byId("recent-activity").innerHTML = recent.length
    ? recent.map((item) => `
      <div class="activity-item">
        <span class="activity-avatar">${escapeHtml(item.registration.slice(0, 1))}</span>
        <span><strong>${escapeHtml(item.registration)} exited</strong><small>${escapeHtml(displayDate(item.exitTime))}</small></span>
        <span class="activity-fee">${escapeHtml(money(item.fee))}</span>
      </div>`).join("")
    : '<div class="empty-inline">No completed parking sessions yet.</div>';
}

function renderSlots(data) {
  const slots = data.slots || [];
  byId("slot-summary").innerHTML = `
    <span><strong>${slots.length}</strong> total spaces</span>
    <span><strong>${data.availableCount}</strong> available</span>
    <span><strong>${data.parkedCount}</strong> occupied</span>`;
  byId("slot-grid").innerHTML = slots.map((slot) => `
    <article class="slot-card ${slot.occupied ? "occupied" : "available"}">
      <div class="slot-card-top"><span>SPACE ${escapeHtml(slot.number)}</span><i class="slot-state"></i></div>
      <strong>${slot.occupied ? escapeHtml(slot.registration || "Occupied") : "Available"}</strong>
      <small>${slot.occupied ? "Currently in use" : "Ready to assign"}</small>
    </article>`).join("");
}

function renderVehicles(data) {
  const filter = byId("vehicle-search").value.trim().toLowerCase();
  const vehicles = (data.vehicles || []).filter((vehicle) =>
    [vehicle.registration, vehicle.owner, vehicle.type, String(vehicle.slot)]
      .some((value) => String(value).toLowerCase().includes(filter)));
  byId("vehicle-count-label").textContent =
    `${data.parkedCount} vehicle${data.parkedCount === 1 ? "" : "s"} currently parked`;
  byId("vehicles-empty").hidden = vehicles.length > 0;
  byId("vehicles-body").innerHTML = vehicles.map((vehicle) => `
    <tr>
      <td><span class="vehicle-reg"><i class="vehicle-mini">${escapeHtml(vehicle.type.slice(0, 1))}</i><strong>${escapeHtml(vehicle.registration)}</strong></span></td>
      <td>${escapeHtml(vehicle.owner)}</td>
      <td><span class="type-pill">${escapeHtml(vehicle.type)}</span></td>
      <td><span class="slot-pill">Space ${escapeHtml(vehicle.slot)}</span></td>
      <td>${escapeHtml(displayDate(vehicle.entryTime))}</td>
      <td><button class="table-action" data-exit="${escapeHtml(vehicle.registration)}">Check out</button></td>
    </tr>`).join("");
}

function renderQueue(data) {
  const queue = data.waiting || [];
  byId("queue-count-label").textContent =
    `${queue.length} vehicle${queue.length === 1 ? "" : "s"} waiting for a space`;
  byId("queue-empty").hidden = queue.length > 0;
  byId("queue-body").innerHTML = queue.map((item) => `
    <tr><td><span class="slot-pill">#${escapeHtml(item.position)} · FCFS</span></td>
      <td><strong>${escapeHtml(item.registration)}</strong></td>
      <td>${escapeHtml(item.owner)}</td><td><span class="type-pill">${escapeHtml(item.type)}</span></td></tr>
  `).join("");
}

function renderHistory(data) {
  const filter = byId("history-search").value.trim().toLowerCase();
  const entries = (data.history || []).filter((item) =>
    [item.registration, item.owner, item.type]
      .some((value) => String(value).toLowerCase().includes(filter)));
  byId("history-empty").hidden = entries.length > 0;
  byId("history-body").innerHTML = entries.map((item) => `
    <tr><td><strong>${escapeHtml(item.registration)}</strong></td>
      <td>${escapeHtml(item.owner)}</td><td><span class="type-pill">${escapeHtml(item.type)}</span></td>
      <td>Space ${escapeHtml(item.slot)}</td><td>${escapeHtml(displayDate(item.entryTime))}</td>
      <td>${escapeHtml(displayDate(item.exitTime))}</td><td><strong>${escapeHtml(money(item.fee))}</strong></td></tr>
  `).join("");
}

function renderSettings(data) {
  const form = byId("settings-form");
  if (form.contains(document.activeElement)) return;
  form.elements.capacity.value = data.capacity;
  form.elements.firstRate.value = data.firstRate;
  form.elements.additionalRate.value = data.additionalRate;
}

function render(data) {
  state.snapshot = data;
  renderDashboard(data);
  renderSlots(data);
  renderVehicles(data);
  renderQueue(data);
  renderHistory(data);
  renderSettings(data);
  byId("load-error").hidden = true;
}

async function refresh(showError = true) {
  try {
    render(await api("/api/state"));
  } catch (error) {
    if (showError) {
      byId("load-error").textContent = error.message;
      byId("load-error").hidden = false;
    }
  }
}

document.querySelectorAll(".nav-item").forEach((item) =>
  item.addEventListener("click", () => showPage(item.dataset.page)));

document.addEventListener("click", async (event) => {
  const goButton = event.target.closest("[data-go]");
  const newVehicle = event.target.closest('[data-action="new-vehicle"]');
  const exitButton = event.target.closest("[data-exit]");
  if (goButton) showPage(goButton.dataset.go);
  if (newVehicle) {
    showPage("vehicles");
    byId("vehicle-form").elements.registration.focus();
  }
  if (exitButton) {
    const registration = exitButton.dataset.exit;
    if (!window.confirm(`Check out ${registration}? The parking fee will be recorded.`)) return;
    try {
      const result = await api("/api/vehicles/exit", {
        method: "POST",
        body: JSON.stringify({ registration })
      });
      await refresh(false);
      showToast(`${result.message} Fee: ${money(result.fee)}.`);
    } catch (error) {
      showToast(error.message, true);
    }
  }
});

byId("vehicle-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const data = Object.fromEntries(new FormData(form).entries());
  try {
    const result = await api("/api/vehicles", {
      method: "POST",
      body: JSON.stringify(data)
    });
    form.reset();
    await refresh(false);
    showToast(result.message);
  } catch (error) {
    showToast(error.message, true);
  }
});

byId("lookup-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const registration = byId("exact-registration").value.trim();
  const resultElement = byId("search-result");
  try {
    const result = await api(`/api/search?registration=${encodeURIComponent(registration)}`);
    resultElement.hidden = false;
    resultElement.innerHTML = result.found
      ? `<strong>${escapeHtml(result.vehicle.registration)}</strong> is parked in space ${escapeHtml(result.vehicle.slot)} · ${escapeHtml(result.vehicle.owner)} · ${escapeHtml(result.vehicle.type)}`
      : `No parked vehicle found for <strong>${escapeHtml(registration)}</strong>.`;
  } catch (error) {
    resultElement.hidden = false;
    resultElement.textContent = error.message;
  }
});

byId("sort-select").addEventListener("change", async (event) => {
  if (!event.target.value) return;
  try {
    await api("/api/sort", {
      method: "POST",
      body: JSON.stringify({ by: event.target.value })
    });
    await refresh(false);
    showToast("Vehicles sorted using the linked-list Merge Sort.");
  } catch (error) {
    showToast(error.message, true);
  } finally {
    event.target.value = "";
  }
});

byId("settings-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const payload = {
    capacity: Number(form.elements.capacity.value),
    firstRate: Number(form.elements.firstRate.value),
    additionalRate: Number(form.elements.additionalRate.value)
  };
  try {
    await api("/api/settings", {
      method: "POST",
      body: JSON.stringify(payload)
    });
    await refresh(false);
    showToast("Settings saved to the local database.");
  } catch (error) {
    showToast(error.message, true);
  }
});

byId("vehicle-search").addEventListener("input", () => {
  if (state.snapshot) renderVehicles(state.snapshot);
});
byId("history-search").addEventListener("input", () => {
  if (state.snapshot) renderHistory(state.snapshot);
});

byId("today-label").textContent = new Date().toLocaleDateString([], {
  weekday: "short", month: "short", day: "numeric", year: "numeric"
});
refresh();
window.setInterval(() => refresh(false), 15000);
