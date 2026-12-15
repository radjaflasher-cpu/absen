#pragma once
#include <Arduino.h>

static const char WEB_STYLE[] PROGMEM = R"=====(:root {
  --bg: #0f172a;
  --surface: #ffffff;
  --line: #cbd5e1;
  --text: #0f172a;
  --muted: #64748b;
  --primary: #1d4ed8;
  --danger: #b91c1c;
  --ok: #166534;
}
* { box-sizing: border-box; }
body {
  margin: 0;
  padding: 16px;
  font-family: system-ui, -apple-system, "Segoe UI", Roboto, Arial, sans-serif;
  background: #eef2f6;
  color: var(--text);
}
.container { max-width: 900px; margin: 0 auto; }
.topbar {
  display: flex; gap: 12px; align-items: center; justify-content: space-between;
  background: var(--bg); color: #fff; padding: 14px 16px; border-radius: 12px;
}
.topbar h1 { font-size: 17px; margin: 0 0 2px; }
.subtitle { margin: 0; font-size: 12px; color: #cbd5e1; }
.status-pill {
  font-size: 11px; padding: 6px 10px; border-radius: 999px;
  background: #334155; color: #e2e8f0; white-space: nowrap;
}
.status-pill.connected { background: #166534; color: #dcfce7; }
.notice-bar, .alert-bar {
  margin-top: 10px; padding: 10px 12px; border-radius: 8px; font-size: 13px;
}
.notice-bar { background: #dbeafe; color: #1e3a8a; }
.alert-bar { background: #fee2e2; color: #991b1b; }
.tabs { display: flex; flex-wrap: wrap; gap: 6px; margin: 14px 0; }
.tab-btn {
  border: 1px solid var(--line); background: #fff; color: var(--text);
  padding: 8px 12px; border-radius: 8px; font-size: 13px; cursor: pointer;
}
.tab-btn.active { background: var(--bg); color: #fff; border-color: var(--bg); }
.tab-content { display: none; }
.tab-content.active { display: block; }
.card {
  background: var(--surface); border: 1px solid var(--line);
  border-radius: 12px; padding: 14px; margin-bottom: 14px;
}
.card-header {
  display: flex; gap: 10px; align-items: flex-start;
  justify-content: space-between; margin-bottom: 10px;
}
.card-header h2 { font-size: 14px; margin: 0 0 4px; }
.hint { font-size: 12px; color: var(--muted); margin: 4px 0; }
.badge { font-size: 11px; background: #e2e8f0; padding: 3px 8px; border-radius: 999px; }
.uid-box {
  font-family: ui-monospace, monospace; font-size: 15px; text-align: center;
  padding: 14px; border: 1px dashed var(--line); border-radius: 8px; background: #f8fafc;
}
.form-group { margin-bottom: 12px; }
label { display: block; font-size: 12px; font-weight: 600; margin-bottom: 5px; }
input[type="text"], input[type="password"], input[type="number"], input[type="time"], input[type="file"] {
  width: 100%; padding: 9px 10px; border: 1px solid var(--line);
  border-radius: 8px; font-size: 14px; background: #fff;
}
.uid-input-row { display: flex; gap: 8px; }
.uid-input-row input { flex: 1; }
.input-with-eye { display: flex; gap: 8px; }
.input-with-eye input { flex: 1; min-width: 0; }
.eye-btn {
  flex-shrink: 0; border: 1px solid var(--line); background: #e2e8f0;
  color: var(--text); border-radius: 8px; padding: 0 12px;
  font-size: 12px; font-weight: 600; cursor: pointer;
}
.btn {
  border: 0; border-radius: 8px; padding: 9px 14px;
  font-size: 13px; font-weight: 600; cursor: pointer;
}
.btn-primary { background: var(--primary); color: #fff; }
.btn-secondary { background: #e2e8f0; color: var(--text); }
.btn-danger { background: var(--danger); color: #fff; }
.section-divider { border: 0; border-top: 1px solid var(--line); margin: 16px 0; }
.list-grid, .schedule-grid { display: grid; gap: 10px; }
.schedule-grid { grid-template-columns: repeat(auto-fill, minmax(260px, 1fr)); }
.person-item { border: 1px solid var(--line); border-radius: 10px; padding: 10px; }
.person-top { display: flex; justify-content: space-between; gap: 8px; align-items: center; }
.person-actions { display: flex; gap: 6px; }
.person-uids { font-size: 12px; color: var(--muted); margin-top: 6px; font-family: ui-monospace, monospace; }
.day-card { border: 1px solid var(--line); border-radius: 10px; padding: 10px; }
.day-top { margin-bottom: 8px; }
.day-toggle { display: flex; gap: 8px; align-items: center; font-size: 13px; font-weight: 600; }
.time-grid-4 { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
.time-field label { font-weight: 500; font-size: 11px; color: var(--muted); }
.timing-grid-2 { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
.popup-backdrop {
  display: none; position: fixed; inset: 0; background: rgba(15, 23, 42, .55);
  align-items: center; justify-content: center; padding: 20px; z-index: 50;
}
.popup-backdrop.show { display: flex; }
.popup-card {
  background: #fff; border-radius: 14px; padding: 18px; max-width: 340px; width: 100%;
}
.popup-title { font-weight: 700; margin-bottom: 8px; }
.popup-title-danger { color: var(--danger); }
.popup-msg { font-size: 13px; color: var(--muted); margin-bottom: 14px; }
.popup-actions { display: flex; gap: 8px; }
textarea {
  width: 100%; min-height: 220px; font-family: ui-monospace, monospace;
  font-size: 12px; border: 1px solid var(--line); border-radius: 8px; padding: 10px;
  background: #f8fafc; color: var(--text); line-height: 1.45;
}
select {
  width: 100%; padding: 9px 10px; border: 1px solid var(--line);
  border-radius: 8px; background: #fff; font-size: 14px;
}
.file-row {
  display: flex; justify-content: space-between; gap: 10px; align-items: center;
  border: 1px solid var(--line); border-radius: 8px; padding: 8px 10px;
  margin-bottom: 8px; font-size: 13px;
}
.file-name { font-family: ui-monospace, monospace; word-break: break-all; }
.file-actions { display: flex; gap: 6px; flex-shrink: 0; }
@media (max-width: 520px) {
  .timing-grid-2, .time-grid-4 { grid-template-columns: 1fr; }
  .topbar { flex-direction: column; align-items: flex-start; }
}
)=====";
