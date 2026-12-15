#pragma once
#include <Arduino.h>

static const char WEB_APP[] PROGMEM = R"=====(function esc(v) {
  return String(v ?? "").replace(/[&<>"']/g, (c) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  }[c]));
}

const WS_TOKEN = window.WS_TOKEN || "";
const wsUrl = `ws://${location.hostname || "192.168.4.1"}:81/?t=${encodeURIComponent(WS_TOKEN)}`;

let ws;
let wsRetryMs = 1000;
let latestUid = "";
let personnelData = [];
let pendingDeleteId = null;
let pendingNewSave = false;
let _popupTimer = null;

const DAY_ORDER = [
  { key: "mon", label: "Senin" },
  { key: "tue", label: "Selasa" },
  { key: "wed", label: "Rabu" },
  { key: "thu", label: "Kamis" },
  { key: "fri", label: "Jumat" },
  { key: "sat", label: "Sabtu" },
  { key: "sun", label: "Minggu" }
];

function showNotice(msg) {
  const box = document.getElementById("noticeBox");
  box.textContent = msg;
  box.style.display = "block";
  clearTimeout(showNotice._t);
  showNotice._t = setTimeout(() => { box.style.display = "none"; }, 4000);
}

function showAttendanceAlert(top, bottom) {
  const box = document.getElementById("alertBox");
  if (!box) return;
  box.textContent = `Peringatan Absen: ${top || "Input Tidak Valid"}${bottom ? " - " + bottom : ""}`;
  box.style.display = "block";
  clearTimeout(showAttendanceAlert._t);
  showAttendanceAlert._t = setTimeout(() => { box.style.display = "none"; }, 6000);
}

function openSavedPopup(message = "Data berhasil disimpan.") {
  const backdrop = document.getElementById("savedPopupBackdrop");
  if (!backdrop) return;
  document.getElementById("savedPopupTitle").textContent = "Disimpan";
  document.getElementById("savedPopupMsg").textContent = message;
  backdrop.classList.add("show");
  backdrop.setAttribute("aria-hidden", "false");
  clearTimeout(_popupTimer);
  _popupTimer = setTimeout(closeSavedPopup, 1800);
}

function closeSavedPopup() {
  const backdrop = document.getElementById("savedPopupBackdrop");
  if (!backdrop) return;
  backdrop.classList.remove("show");
  backdrop.setAttribute("aria-hidden", "true");
  clearTimeout(_popupTimer);
}

function openDeleteConfirm(id) {
  const person = personnelData.find((p) => p.id === id);
  pendingDeleteId = id;
  const backdrop = document.getElementById("deleteConfirmBackdrop");
  if (!backdrop) return;
  document.getElementById("deleteConfirmMsg").textContent = person
    ? `Hapus data personil ${person.id || id} (${person.name || "Tanpa Nama"}) dari LittleFS?`
    : `Hapus data personil ${id} dari LittleFS?`;
  backdrop.classList.add("show");
  backdrop.setAttribute("aria-hidden", "false");
}

function closeDeleteConfirm() {
  pendingDeleteId = null;
  const backdrop = document.getElementById("deleteConfirmBackdrop");
  if (!backdrop) return;
  backdrop.classList.remove("show");
  backdrop.setAttribute("aria-hidden", "true");
}

function setWsStatus(connected) {
  const el = document.getElementById("wsStatus");
  if (!el) return;
  if (connected) {
    el.textContent = "Terhubung ke WebSocket ESP32";
    el.classList.add("connected");
  } else {
    el.textContent = "WebSocket Terputus";
    el.classList.remove("connected");
  }
}

function renderSchedule(days = {}) {
  const container = document.getElementById("scheduleList");
  container.innerHTML = "";
  DAY_ORDER.forEach(({ key, label }) => {
    const cfg = days[key] || {};
    const card = document.createElement("div");
    card.className = "day-card";
    card.dataset.day = key;
    card.innerHTML = `
      <div class="day-top">
        <label class="day-toggle">
          <input type="checkbox" class="day-enabled" ${cfg.enabled ? "checked" : ""}>
          <span>${label}</span>
        </label>
      </div>
      <div class="time-grid-4">
        <div class="time-field"><label>Mulai Absen</label><input type="time" class="time-start" value="${esc(cfg.start || "09:00")}"></div>
        <div class="time-field"><label>Akhir Absen</label><input type="time" class="time-end" value="${esc(cfg.end || "09:05")}"></div>
        <div class="time-field"><label>Mulai Terlambat</label><input type="time" class="time-late-start" value="${esc(cfg.lateStart || "09:06")}"></div>
        <div class="time-field"><label>Akhir Terlambat</label><input type="time" class="time-late-end" value="${esc(cfg.lateEnd || "21:00")}"></div>
      </div>`;
    container.appendChild(card);
  });
}

function collectSchedulePayload() {
  const out = {};
  DAY_ORDER.forEach(({ key }) => {
    const card = document.querySelector(`.day-card[data-day="${key}"]`);
    if (!card) return;
    out[key] = {
      enabled: card.querySelector(".day-enabled").checked,
      start: card.querySelector(".time-start").value || "09:00",
      end: card.querySelector(".time-end").value || "09:05",
      lateStart: card.querySelector(".time-late-start").value || "09:06",
      lateEnd: card.querySelector(".time-late-end").value || "21:00"
    };
  });
  return out;
}

function applyTimingConfig(cfg = {}) {
  document.getElementById("syncIntervalMs").value = cfg.syncIntervalMs ?? 60000;
  document.getElementById("postIntervalMs").value = cfg.postIntervalMs ?? 5000;
  document.getElementById("bootPollMs").value = cfg.bootPollMs ?? 1000;
  document.getElementById("lcdStatusHoldMs").value = cfg.lcdStatusHoldMs ?? 6000;
  document.getElementById("marqueeStepMs").value = cfg.marqueeStepMs ?? 380;
  document.getElementById("idleTopText").value = cfg.idleTopText || "";
  document.getElementById("idleBottomText").value = cfg.idleBottomText || "";
  document.getElementById("unknownUidTopText").value = cfg.unknownUidTopText || "Tidak terdaftar";
  document.getElementById("unknownUidBottomText").value = cfg.unknownUidBottomText || "";
}

function applyServerConfig(cfg = {}) {
  document.getElementById("serverUrl").value = cfg.gsheetUrl || "";
  const el = document.getElementById("serverStatus");
  if (cfg.probe === 1) el.textContent = "Server baru (batch)";
  else if (cfg.probe === 0) el.textContent = "Server lama (kompatibel)";
  else el.textContent = cfg.valid ? "URL valid" : "Belum valid";
}

function renderPersonnel(list) {
  personnelData = Array.isArray(list) ? list : [];
  const container = document.getElementById("personnelList");
  document.getElementById("personnelCount").textContent = `${personnelData.length} data`;

  if (personnelData.length === 0) {
    container.innerHTML = `<p class="hint">Belum ada data personil tersimpan.</p>`;
    return;
  }

  container.innerHTML = "";
  personnelData.forEach((p) => {
    const uids = Array.isArray(p.uids) ? p.uids.join(", ") : "";
    const item = document.createElement("div");
    item.className = "person-item";
    item.innerHTML = `
      <div class="person-top">
        <div><strong>${esc(p.id)}</strong> - <span>${esc(p.name)}</span></div>
        <div class="person-actions">
          <button type="button" class="btn btn-secondary" data-act="edit" data-id="${esc(p.id)}">Edit</button>
          <button type="button" class="btn btn-danger" data-act="delete" data-id="${esc(p.id)}">Hapus</button>
        </div>
      </div>
      <div class="person-uids">UID: ${esc(uids) || "-"}</div>`;
    container.appendChild(item);
  });
}

window.editPerson = function (id) {
  const person = personnelData.find((p) => p.id === id);
  if (!person) return;
  document.getElementById("editId").value = person.id || "";
  document.getElementById("personName").value = person.name || "";
  document.getElementById("personUids").value = Array.isArray(person.uids) ? person.uids.join(", ") : "";
  document.getElementById("formTitle").textContent = `Edit Personil (${person.id})`;
};

window.deletePerson = function (id) { openDeleteConfirm(id); };

function connectWebSocket() {
  ws = new WebSocket(wsUrl);

  ws.onopen = () => {
    wsRetryMs = 1000;
    setWsStatus(true);
    ws.send(JSON.stringify({ type: "get_personnel" }));
    ws.send(JSON.stringify({ type: "get_schedule" }));
    ws.send(JSON.stringify({ type: "get_timing" }));
    ws.send(JSON.stringify({ type: "get_wifi" }));
    ws.send(JSON.stringify({ type: "get_server" }));
  };

  ws.onclose = () => {
    setWsStatus(false);
    setTimeout(connectWebSocket, wsRetryMs);
    wsRetryMs = Math.min(wsRetryMs * 2, 10000);
  };

  ws.onerror = () => setWsStatus(false);

  ws.onmessage = (event) => {
    let msg;
    try { msg = JSON.parse(event.data); } catch { return; }

    if (msg.type === "uid_scanned" && msg.uid) {
      latestUid = String(msg.uid).toUpperCase();
      document.getElementById("latestUidBox").textContent = latestUid;
    } else if (msg.type === "personnel_list") {
      renderPersonnel(msg.data);
    } else if (msg.type === "schedule_config") {
      renderSchedule(msg.days);
    } else if (msg.type === "timing_config") {
      applyTimingConfig(msg);
    } else if (msg.type === "server_config") {
      applyServerConfig(msg);
    } else if (msg.type === "attendance_alert") {
      showAttendanceAlert(msg.top, msg.bottom);
    } else if (msg.type === "wifi_config") {
      document.getElementById("wifiStaSsid").value = msg.staSsid || "";
      document.getElementById("wifiStaPass").value = msg.staPass || "";
      document.getElementById("wifiApSsid").value = msg.apSsid || "";
      document.getElementById("wifiApPass").value = msg.apPass || "";
    } else if (msg.type === "saved_popup") {
      openSavedPopup(msg.message || "Data berhasil disimpan.");
      if (pendingNewSave) {
        pendingNewSave = false;
        document.getElementById("resetFormBtn").click();
      }
    } else if (msg.type === "notice" && msg.message) {
      showNotice(msg.message);
    }
  };
}

document.querySelectorAll(".tab-btn").forEach((btn) => {
  btn.addEventListener("click", () => {
    document.querySelectorAll(".tab-btn").forEach((b) => b.classList.remove("active"));
    document.querySelectorAll(".tab-content").forEach((c) => c.classList.remove("active"));
    btn.classList.add("active");
    document.getElementById(btn.dataset.tab).classList.add("active");
  });
});

document.querySelectorAll(".eye-btn").forEach((btn) => {
  btn.addEventListener("click", () => {
    const input = document.getElementById(btn.dataset.target);
    if (!input) return;
    const show = input.type === "password";
    input.type = show ? "text" : "password";
    btn.textContent = show ? "Sembunyi" : "Lihat";
  });
});

document.getElementById("clearUidBtn").addEventListener("click", () => {
  latestUid = "";
  document.getElementById("latestUidBox").textContent = "Tempelkan kartu/tag ke RC522...";
});

document.getElementById("virtualScanBtn").addEventListener("click", () => {
  if (!latestUid) { showNotice("Belum ada UID. Tempelkan kartu dulu."); return; }
  if (!ws || ws.readyState !== WebSocket.OPEN) { showNotice("WebSocket belum terhubung."); return; }
  ws.send(JSON.stringify({ type: "virtual_scan", uid: latestUid }));
});

document.getElementById("useLatestUidBtn").addEventListener("click", () => {
  if (!latestUid) return;
  const input = document.getElementById("personUids");
  const parts = input.value.split(/[;,]/).map((s) => s.trim().toUpperCase()).filter(Boolean);
  if (!parts.includes(latestUid)) parts.push(latestUid);
  input.value = parts.join(", ");
});

document.getElementById("resetFormBtn").addEventListener("click", () => {
  document.getElementById("editId").value = "";
  document.getElementById("personName").value = "";
  document.getElementById("personUids").value = "";
  document.getElementById("formTitle").textContent = "Tambah / Edit Personil";
});

document.getElementById("personnelList").addEventListener("click", (e) => {
  const btn = e.target.closest("button[data-act]");
  if (!btn) return;
  if (btn.dataset.act === "edit") window.editPerson(btn.dataset.id);
  else window.deletePerson(btn.dataset.id);
});

document.getElementById("personnelForm").addEventListener("submit", (e) => {
  e.preventDefault();
  if (!ws || ws.readyState !== WebSocket.OPEN) { showNotice("WebSocket belum terhubung."); return; }
  const name = document.getElementById("personName").value.trim();
  if (!name) return;
  const editId = document.getElementById("editId").value.trim();
  pendingNewSave = editId.length === 0;
  ws.send(JSON.stringify({
    type: "save_personnel",
    id: editId,
    name,
    uids: document.getElementById("personUids").value.split(/[;,]/).map((u) => u.trim().toUpperCase()).filter(Boolean)
  }));
});

document.getElementById("saveScheduleBtn").addEventListener("click", () => {
  if (!ws || ws.readyState !== WebSocket.OPEN) { showNotice("WebSocket belum terhubung."); return; }
  ws.send(JSON.stringify({ type: "save_schedule", days: collectSchedulePayload() }));
});

document.getElementById("timingForm").addEventListener("submit", (e) => {
  e.preventDefault();
  if (!ws || ws.readyState !== WebSocket.OPEN) { showNotice("WebSocket belum terhubung."); return; }

  const payload = {
    type: "save_timing",
    syncIntervalMs: Number(document.getElementById("syncIntervalMs").value),
    postIntervalMs: Number(document.getElementById("postIntervalMs").value),
    bootPollMs: Number(document.getElementById("bootPollMs").value),
    lcdStatusHoldMs: Number(document.getElementById("lcdStatusHoldMs").value),
    marqueeStepMs: Number(document.getElementById("marqueeStepMs").value),
    idleTopText: document.getElementById("idleTopText").value,
    idleBottomText: document.getElementById("idleBottomText").value,
    unknownUidTopText: document.getElementById("unknownUidTopText").value.trim() || "Tidak terdaftar",
    unknownUidBottomText: document.getElementById("unknownUidBottomText").value
  };

  const bad =
    payload.syncIntervalMs < 1000 || payload.syncIntervalMs > 3600000 ||
    payload.postIntervalMs < 1000 || payload.postIntervalMs > 600000 ||
    payload.bootPollMs < 200 || payload.bootPollMs > 60000 ||
    payload.lcdStatusHoldMs < 500 || payload.lcdStatusHoldMs > 60000 ||
    payload.marqueeStepMs < 80 || payload.marqueeStepMs > 5000;

  if (bad) { showNotice("Periksa kembali rentang nilai waktu (ms)"); return; }
  ws.send(JSON.stringify(payload));
});

document.getElementById("serverForm").addEventListener("submit", (e) => {
  e.preventDefault();
  if (!ws || ws.readyState !== WebSocket.OPEN) { showNotice("WebSocket belum terhubung."); return; }
  const url = document.getElementById("serverUrl").value.trim();
  if (!/^https:\/\/script\.google\.com\/macros\/s\/.+\/exec$/.test(url)) {
    showNotice("URL harus https://script.google.com/macros/s/.../exec");
    return;
  }
  ws.send(JSON.stringify({ type: "save_server", url }));
});

document.getElementById("wifiStaForm").addEventListener("submit", (e) => {
  e.preventDefault();
  if (!ws || ws.readyState !== WebSocket.OPEN) { showNotice("WebSocket belum terhubung."); return; }
  ws.send(JSON.stringify({
    type: "save_wifi_sta",
    ssid: document.getElementById("wifiStaSsid").value.trim(),
    password: document.getElementById("wifiStaPass").value
  }));
});

document.getElementById("wifiApForm").addEventListener("submit", (e) => {
  e.preventDefault();
  if (!ws || ws.readyState !== WebSocket.OPEN) { showNotice("WebSocket belum terhubung."); return; }
  const pass = document.getElementById("wifiApPass").value;
  if (pass.length > 0 && pass.length < 8) { showNotice("Password Wi-Fi AP minimal 8 karakter"); return; }
  ws.send(JSON.stringify({
    type: "save_wifi_ap",
    ssid: document.getElementById("wifiApSsid").value.trim(),
    password: pass
  }));
});

document.getElementById("savedPopupOkBtn").addEventListener("click", closeSavedPopup);
document.getElementById("savedPopupBackdrop").addEventListener("click", (e) => {
  if (e.target === e.currentTarget) closeSavedPopup();
});

document.getElementById("deleteCancelBtn").addEventListener("click", closeDeleteConfirm);
document.getElementById("deleteConfirmBtn").addEventListener("click", () => {
  const id = pendingDeleteId;
  closeDeleteConfirm();
  if (!id || !ws || ws.readyState !== WebSocket.OPEN) return;
  ws.send(JSON.stringify({ type: "delete_personnel", id }));
});
document.getElementById("deleteConfirmBackdrop").addEventListener("click", (e) => {
  if (e.target === e.currentTarget) closeDeleteConfirm();
});

// ---------- berkas ----------
async function loadFiles() {
  const box = document.getElementById("fileList");
  box.innerHTML = "<p class=\"hint\">Memuat...</p>";
  try {
    const res = await fetch("/api/files");
    const data = await res.json();

    document.getElementById("fsUsage").textContent =
      `Terpakai ${Math.round(data.used / 1024)} KB dari ${Math.round(data.total / 1024)} KB`;

    if (!data.files || data.files.length === 0) {
      box.innerHTML = "<p class=\"hint\">Tidak ada berkas.</p>";
      return;
    }

    box.innerHTML = "";
    data.files.forEach((f) => {
      const row = document.createElement("div");
      row.className = "file-row";

      const nameEl = document.createElement("span");
      nameEl.className = "file-name";
      nameEl.textContent = `${f.name} (${f.size} B)`;
      row.appendChild(nameEl);

      const acts = document.createElement("div");
      acts.className = "file-actions";

      if (f.managed) {
        const dl = document.createElement("button");
        dl.className = "btn btn-secondary";
        dl.textContent = "Unduh";
        dl.onclick = () => { location.href = "/api/file/download?path=" + encodeURIComponent(f.name); };
        acts.appendChild(dl);

        const del = document.createElement("button");
        del.className = "btn btn-danger";
        del.textContent = "Hapus";
        del.onclick = async () => {
          if (!confirm(`Hapus ${f.name}?`)) return;
          const r = await fetch("/api/file/delete?path=" + encodeURIComponent(f.name), { method: "POST" });
          const d = await r.json();
          showNotice(d.ok ? `${f.name} dihapus` : `Gagal: ${d.error}`);
          loadFiles();
        };
        acts.appendChild(del);
      }

      row.appendChild(acts);
      box.appendChild(row);
    });
  } catch {
    box.innerHTML = "<p class=\"hint\">Gagal memuat daftar berkas.</p>";
  }
}

document.getElementById("refreshFilesBtn").addEventListener("click", loadFiles);

document.getElementById("loadEditorBtn").addEventListener("click", async () => {
  const status = document.getElementById("editorStatus");
  status.textContent = "Memuat...";
  try {
    const res = await fetch("/api/file/download?path=%2Fpersonnel.json");
    const text = await res.text();
    document.getElementById("editor").value = JSON.stringify(JSON.parse(text), null, 2);
    status.textContent = "Dimuat.";
  } catch {
    status.textContent = "Gagal memuat atau JSON rusak.";
  }
});

document.getElementById("saveEditorBtn").addEventListener("click", async () => {
  const status = document.getElementById("editorStatus");
  const raw = document.getElementById("editor").value;
  try {
    JSON.parse(raw);
  } catch {
    status.textContent = "JSON tidak valid, periksa koma dan tanda kutip.";
    return;
  }

  status.textContent = "Menyimpan...";
  const res = await fetch("/api/file/upload?path=%2Fpersonnel.json", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: raw
  });
  const data = await res.json();
  status.textContent = data.ok ? "Tersimpan." : `Gagal: ${data.error}`;
  if (data.ok) loadFiles();
});

document.getElementById("uploadBtn").addEventListener("click", async () => {
  const input = document.getElementById("uploadFile");
  const target = document.getElementById("uploadTarget").value;
  if (!input.files || input.files.length === 0) { showNotice("Pilih berkas dulu"); return; }

  const text = await input.files[0].text();
  const res = await fetch("/api/file/upload?path=" + encodeURIComponent(target), {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: text
  });
  const data = await res.json();
  showNotice(data.ok ? `${target} diunggah` : `Gagal: ${data.error}`);
  if (data.ok) loadFiles();
});

document.querySelector('[data-tab="filesTab"]').addEventListener("click", loadFiles);

renderSchedule();
connectWebSocket();
)=====";
