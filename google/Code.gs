const SHEET_NAME = "Absensi";
const TIMEZONE   = "Asia/Jakarta";
const VERSION    = "2026-12-batch2";

const TITLE_ROW      = 1;
const RECAP_NAME_ROW = 2;
const ONTIME_ROW     = 3;
const LATE_ROW       = 4;
const HEADER_ROW     = 5;
const START_DATE_ROW = 6;

const COLOR_BANNER_BG    = "#0F172A";
const COLOR_BANNER_FG    = "#FFFFFF";
const COLOR_RECAP_HDR_BG = "#1E293B";
const COLOR_RECAP_HDR_FG = "#F8FAFC";
const COLOR_ONTIME_ROW_BG = "#DCFCE7";
const COLOR_ONTIME_ROW_FG = "#166534";
const COLOR_LATE_ROW_BG  = "#FEE2E2";
const COLOR_LATE_ROW_FG  = "#991B1B";
const COLOR_HEADER_BG    = "#1E293B";
const COLOR_HEADER_FG    = "#F8FAFC";
const COLOR_DATE_BG_EVEN = "#F8FAFC";
const COLOR_DATE_BG_ODD  = "#EEF2F6";
const COLOR_DATE_FG      = "#0F172A";
const COLOR_WKND_DATE_BG = "#FEF3C7";
const COLOR_WKND_DATE_FG = "#92400E";
const COLOR_WKND_CELL_BG = "#FFFDF5";
const COLOR_CELL_EVEN_BG = "#FFFFFF";
const COLOR_CELL_ODD_BG  = "#F8FAFC";
const COLOR_CELL_FG      = "#0F172A";
const COLOR_BORDER       = "#CBD5E1";
const COLOR_ONTIME_BG    = "#DCFCE7";
const COLOR_ONTIME_FG    = "#166534";
const COLOR_LATE_BG      = "#FEE2E2";
const COLOR_LATE_FG      = "#991B1B";

function getOrCreateAttendanceSheet() {
  const ss = SpreadsheetApp.getActiveSpreadsheet();
  return ss.getSheetByName(SHEET_NAME) || ss.insertSheet(SHEET_NAME);
}

function normalizeDateStr(val, tz) {
  if (!val) return "";
  if (Object.prototype.toString.call(val) === "[object Date]" && !isNaN(val.getTime())) {
    return Utilities.formatDate(val, tz, "yyyy-MM-dd");
  }
  const str = String(val).trim();
  if (/^\d{4}-\d{2}-\d{2}$/.test(str)) return str;
  const parsed = new Date(str);
  if (!isNaN(parsed.getTime())) return Utilities.formatDate(parsed, tz, "yyyy-MM-dd");
  return str;
}

function normalizeTimeStr(val, tz) {
  if (!val) return "";
  if (Object.prototype.toString.call(val) === "[object Date]" && !isNaN(val.getTime())) {
    return Utilities.formatDate(val, tz, "HH:mm:ss");
  }
  const str = String(val).replace(/^'/, "").trim();
  const m = str.match(/(\d{1,2}:\d{2}(?::\d{2})?)/);
  if (!m) return "";
  const p = m[1].split(":");
  return ("0" + p[0]).slice(-2) + ":" + ("0" + p[1]).slice(-2) + ":" + (p[2] ? ("0" + p[2]).slice(-2) : "00");
}

function isRedHex(hex) {
  const h = String(hex || "").trim().toUpperCase();
  return h === "#FEE2E2" || h === "#FECACA" || h === "#FCA5A5" || h === "#F87171";
}

function parseCellAttendance(cell) {
  const raw = cell.getValue();
  const s = String(raw || "").trim();
  if (!s || s === "-") return null;
  const time = normalizeTimeStr(raw, TIMEZONE);
  if (!time) return null;
  return { time: time, status: isRedHex(cell.getBackground()) ? "LATE" : "ON_TIME" };
}

function parseRosterNamesParam(raw) {
  const out = [];
  const parts = String(raw || "").split(",");
  for (let i = 0; i < parts.length; i++) {
    const n = String(parts[i] || "").trim();
    if (!n) continue;
    let dup = false;
    for (let j = 0; j < out.length; j++) if (out[j].toLowerCase() === n.toLowerCase()) dup = true;
    if (!dup) out.push(n);
  }
  return out;
}

function jsonResponse(obj) {
  return ContentService.createTextOutput(JSON.stringify(obj)).setMimeType(ContentService.MimeType.JSON);
}

function getMonthPartsInTz(dateObj, tz) {
  const iso = Utilities.formatDate(dateObj, tz, "yyyy-MM-dd");
  const p = iso.split("-");
  const year = parseInt(p[0], 10);
  const month = parseInt(p[1], 10);
  return { isoDate: iso, year: year, month: month, daysInMonth: new Date(year, month, 0).getDate() };
}

function isWeekendIsoDate(iso) {
  const p = iso.split("-");
  if (p.length !== 3) return false;
  const d = new Date(Date.UTC(parseInt(p[0], 10), parseInt(p[1], 10) - 1, parseInt(p[2], 10), 12, 0, 0));
  const w = d.getUTCDay();
  return w === 0 || w === 6;
}

function formatMonthTitle(year, month) {
  const bulan = ["Januari","Februari","Maret","April","Mei","Juni","Juli","Agustus","September","Oktober","November","Desember"];
  return "ABSENSI " + (bulan[(month - 1 + 12) % 12] || "").toUpperCase() + " " + year;
}

function computePersonColWidth(name) {
  return Math.max(125, Math.min(220, String(name || "").trim().length * 9 + 36));
}

// ---- banner: merge ulang selebar kolom terakhir ----
function refreshBanner(sheet) {
  const lastCol = Math.max(sheet.getLastColumn(), 2);
  const mp = getMonthPartsInTz(new Date(), TIMEZONE);
  const rng = sheet.getRange(TITLE_ROW, 1, 1, lastCol);
  rng.breakApart();
  rng.merge()
    .setValue(formatMonthTitle(mp.year, mp.month))
    .setBackground(COLOR_BANNER_BG).setFontColor(COLOR_BANNER_FG)
    .setFontFamily("Arial").setFontSize(12).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle");
  sheet.setRowHeight(TITLE_ROW, 34);
  applyColumnSizing(sheet, lastCol);
}

function styleBannerAndRecapLabels(sheet, totalCols, monthLabel) {
  const safe = Math.max(totalCols, 2);
  sheet.getRange(TITLE_ROW, 1, 1, safe).breakApart();
  sheet.getRange(TITLE_ROW, 1, 1, safe).merge()
    .setValue(monthLabel)
    .setBackground(COLOR_BANNER_BG).setFontColor(COLOR_BANNER_FG)
    .setFontFamily("Arial").setFontSize(12).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle");
  sheet.setRowHeight(TITLE_ROW, 34);

  const labels = [
    [RECAP_NAME_ROW, "status", COLOR_RECAP_HDR_BG, COLOR_RECAP_HDR_FG, 24],
    [ONTIME_ROW, "ontime", COLOR_ONTIME_ROW_BG, COLOR_ONTIME_ROW_FG, 22],
    [LATE_ROW, "late", COLOR_LATE_ROW_BG, COLOR_LATE_ROW_FG, 22]
  ];
  for (let i = 0; i < labels.length; i++) {
    const L = labels[i];
    sheet.getRange(L[0], 1).setValue(L[1])
      .setBackground(L[2]).setFontColor(L[3])
      .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
      .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(false);
    sheet.setRowHeight(L[0], L[4]);
  }
}

function updateRecapColumnFast(sheet, col) {
  const lastRow = sheet.getLastRow();
  const rows = (lastRow >= START_DATE_ROW) ? (lastRow - START_DATE_ROW + 1) : 0;
  const name = String(sheet.getRange(HEADER_ROW, col).getValue() || "").trim();

  let ontime = 0, late = 0;
  if (rows > 0) {
    const rng = sheet.getRange(START_DATE_ROW, col, rows, 1);
    const vals = rng.getValues();
    const bgs = rng.getBackgrounds();
    for (let r = 0; r < rows; r++) {
      if (!normalizeTimeStr(vals[r][0], TIMEZONE)) continue;
      if (isRedHex(bgs[r][0])) late++; else ontime++;
    }
  }

  sheet.getRange(RECAP_NAME_ROW, col).setValue(name);
  sheet.getRange(ONTIME_ROW, col, 2, 1)
    .setValues([[ontime], [late]])
    .setBackgrounds([[COLOR_ONTIME_ROW_BG], [COLOR_LATE_ROW_BG]])
    .setFontColors([[COLOR_ONTIME_ROW_FG], [COLOR_LATE_ROW_FG]])
    .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle")
    .setNumberFormat("0");
}

function updateRecapRowsFast(sheet) {
  const lastCol = sheet.getLastColumn();
  if (lastCol < 2) return;
  const lastRow = sheet.getLastRow();
  const rows = (lastRow >= START_DATE_ROW) ? (lastRow - START_DATE_ROW + 1) : 0;

  const names = sheet.getRange(HEADER_ROW, 2, 1, lastCol - 1).getValues()[0];
  let vals = [], bgs = [];
  if (rows > 0) {
    const rng = sheet.getRange(START_DATE_ROW, 2, rows, lastCol - 1);
    vals = rng.getValues();
    bgs = rng.getBackgrounds();
  }

  const ontimeRow = [], lateRow = [];
  for (let c = 0; c < lastCol - 1; c++) {
    let o = 0, l = 0;
    for (let r = 0; r < rows; r++) {
      if (!normalizeTimeStr(vals[r][c], TIMEZONE)) continue;
      if (isRedHex(bgs[r][c])) l++; else o++;
    }
    ontimeRow.push(o);
    lateRow.push(l);
  }

  const w = lastCol - 1;
  sheet.getRange(RECAP_NAME_ROW, 2, 1, w)
    .setValues([names.map(n => String(n || "").trim())])
    .setBackground(COLOR_RECAP_HDR_BG).setFontColor(COLOR_RECAP_HDR_FG)
    .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(false);
  sheet.getRange(ONTIME_ROW, 2, 1, w).setValues([ontimeRow])
    .setBackground(COLOR_ONTIME_ROW_BG).setFontColor(COLOR_ONTIME_ROW_FG)
    .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setNumberFormat("0");
  sheet.getRange(LATE_ROW, 2, 1, w).setValues([lateRow])
    .setBackground(COLOR_LATE_ROW_BG).setFontColor(COLOR_LATE_ROW_FG)
    .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setNumberFormat("0");
}

function applyColumnSizing(sheet, totalCols) {
  sheet.setColumnWidth(1, 130);
  for (let c = 2; c <= totalCols; c++) {
    sheet.setColumnWidth(c, computePersonColWidth(sheet.getRange(HEADER_ROW, c).getValue()));
  }
}

function isSheetEmptyOrDifferentMonth(sheet, mp) {
  const lastRow = sheet.getLastRow();
  let headerA = "";
  if (lastRow >= HEADER_ROW) headerA = String(sheet.getRange(HEADER_ROW, 1).getValue() || "").trim().toLowerCase();

  let prefix = "";
  if (lastRow >= START_DATE_ROW) {
    const d = normalizeDateStr(sheet.getRange(START_DATE_ROW, 1).getValue(), TIMEZONE);
    if (/^\d{4}-\d{2}-\d{2}$/.test(d)) prefix = d.slice(0, 7);
  }
  const current = String(mp.year) + "-" + ("0" + mp.month).slice(-2);
  return (lastRow === 0 || headerA !== "tanggal" || prefix !== current);
}

function ensureMonthlyMatrixSheet(sheet, nowDate, initialNames) {
  const mp = getMonthPartsInTz(nowDate, TIMEZONE);
  if (!isSheetEmptyOrDifferentMonth(sheet, mp)) return sheet;

  const names = [];
  if (Array.isArray(initialNames)) {
    for (let i = 0; i < initialNames.length; i++) {
      const n = String(initialNames[i] || "").trim();
      if (n && names.indexOf(n) === -1) names.push(n);
    }
  } else {
    const n = String(initialNames || "").trim();
    if (n) names.push(n);
  }
  if (names.length === 0) names.push("Personil 1");

  const prefix = String(mp.year) + "-" + ("0" + mp.month).slice(-2);
  sheet.clear();
  sheet.clearFormats();
  sheet.setHiddenGridlines(false);

  const totalCols = 1 + names.length;
  styleBannerAndRecapLabels(sheet, totalCols, formatMonthTitle(mp.year, mp.month));

  sheet.getRange(HEADER_ROW, 1, 1, totalCols)
    .setValues([["tanggal"].concat(names)])
    .setBackground(COLOR_HEADER_BG).setFontColor(COLOR_HEADER_FG)
    .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(false);
  sheet.setRowHeight(HEADER_ROW, 28);

  const dateVals = [], cellBgs = [], cellFgs = [];
  for (let day = 1; day <= mp.daysInMonth; day++) {
    const iso = prefix + "-" + ("0" + day).slice(-2);
    const wk = isWeekendIsoDate(iso);
    const even = ((day - 1) % 2 === 0);
    dateVals.push([iso]);
    cellBgs.push(wk ? COLOR_WKND_CELL_BG : (even ? COLOR_CELL_EVEN_BG : COLOR_CELL_ODD_BG));
    cellFgs.push(COLOR_CELL_FG);
  }

  sheet.getRange(START_DATE_ROW, 1, mp.daysInMonth, 1)
    .setValues(dateVals).setNumberFormat("@")
    .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(false);

  sheet.getRange(START_DATE_ROW, 2, mp.daysInMonth, names.length)
    .setValues(Array.from({ length: mp.daysInMonth }, () => new Array(names.length).fill("")))
    .setBackgrounds(cellBgs.map(b => [b]))
    .setFontColors(cellFgs.map(f => [f]))
    .setFontFamily("Arial").setFontSize(10).setFontWeight("normal")
    .setHorizontalAlignment("center").setVerticalAlignment("middle")
    .setWrap(false).setNumberFormat("@");

  for (let i = 0; i < mp.daysInMonth; i++) {
    const r = START_DATE_ROW + i;
    const wk = isWeekendIsoDate(dateVals[i][0]);
    sheet.setRowHeight(r, 24);
    sheet.getRange(r, 1)
      .setBackground(wk ? COLOR_WKND_DATE_BG : (((i % 2) === 0) ? COLOR_DATE_BG_EVEN : COLOR_DATE_BG_ODD))
      .setFontColor(wk ? COLOR_WKND_DATE_FG : COLOR_DATE_FG);
  }

  sheet.getRange(HEADER_ROW, 1, mp.daysInMonth + 1, totalCols)
    .setBorder(true, true, true, true, true, true, COLOR_BORDER, SpreadsheetApp.BorderStyle.SOLID);

  sheet.setFrozenRows(HEADER_ROW);
  sheet.setFrozenColumns(1);
  updateRecapRowsFast(sheet);
  applyColumnSizing(sheet, totalCols);
  return sheet;
}

function ensurePersonColumnFast(sheet, personName) {
  const clean = String(personName || "").trim();
  if (!clean) return -1;

  const lastCol = Math.max(sheet.getLastColumn(), 1);
  const header = sheet.getRange(HEADER_ROW, 1, 1, lastCol).getValues()[0];
  for (let c = 2; c <= header.length; c++) {
    if (String(header[c - 1] || "").trim().toLowerCase() === clean.toLowerCase()) return c;
  }

  let target = -1;
  for (let c = 2; c <= header.length; c++) {
    if (!String(header[c - 1] || "").trim()) { target = c; break; }
  }
  if (target === -1) target = lastCol + 1;

  const lastRow = Math.max(sheet.getLastRow(), START_DATE_ROW);
  const rows = Math.max(lastRow - START_DATE_ROW + 1, 1);

  const dates = sheet.getRange(START_DATE_ROW, 1, rows, 1).getValues();
  const existVals = sheet.getRange(START_DATE_ROW, target, rows, 1).getValues();
  const existBgs = sheet.getRange(START_DATE_ROW, target, rows, 1).getBackgrounds();

  const outVals = [], outBgs = [], outFgs = [], outW = [];
  for (let i = 0; i < rows; i++) {
    const wk = isWeekendIsoDate(normalizeDateStr(dates[i][0], TIMEZONE));
    const even = (i % 2 === 0);
    const t = normalizeTimeStr(existVals[i][0], TIMEZONE);
    if (t) {
      const late = isRedHex(existBgs[i][0]);
      outVals.push([t]);
      outBgs.push([late ? COLOR_LATE_BG : COLOR_ONTIME_BG]);
      outFgs.push([late ? COLOR_LATE_FG : COLOR_ONTIME_FG]);
      outW.push(["bold"]);
    } else {
      outVals.push([""]);
      outBgs.push([wk ? COLOR_WKND_CELL_BG : (even ? COLOR_CELL_EVEN_BG : COLOR_CELL_ODD_BG)]);
      outFgs.push([COLOR_CELL_FG]);
      outW.push(["normal"]);
    }
  }

  sheet.getRange(HEADER_ROW, target).setValue(clean)
    .setBackground(COLOR_HEADER_BG).setFontColor(COLOR_HEADER_FG)
    .setFontFamily("Arial").setFontSize(10).setFontWeight("bold")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(false);

  sheet.getRange(START_DATE_ROW, target, rows, 1)
    .setValues(outVals).setBackgrounds(outBgs).setFontColors(outFgs).setFontWeights(outW)
    .setNumberFormat("@").setFontFamily("Arial").setFontSize(10)
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(false)
    .setBorder(true, true, true, true, true, true, COLOR_BORDER, SpreadsheetApp.BorderStyle.SOLID);

  sheet.setColumnWidth(target, computePersonColWidth(clean));
  return target;
}

function ensureColumnsFast(sheet, names) {
  const lastCol = Math.max(sheet.getLastColumn(), 1);
  const header = sheet.getRange(HEADER_ROW, 1, 1, lastCol).getValues()[0];
  const map = {};
  for (let c = 2; c <= header.length; c++) {
    const n = String(header[c - 1] || "").trim().toLowerCase();
    if (n) map[n] = c;
  }

  let added = false;
  for (let i = 0; i < names.length; i++) {
    const clean = String(names[i] || "").trim();
    if (!clean) continue;
    const k = clean.toLowerCase();
    if (map[k]) continue;
    const col = ensurePersonColumnFast(sheet, clean);
    if (col > 0) { map[k] = col; added = true; }
  }
  if (added) refreshBanner(sheet);
  return map;
}

function addPersonColumnManual(personName) {
  const lock = LockService.getScriptLock();
  lock.waitLock(15000);
  try {
    const sheet = getOrCreateAttendanceSheet();
    ensureMonthlyMatrixSheet(sheet, new Date(), personName);
    ensurePersonColumnFast(sheet, personName);
    refreshBanner(sheet);
    updateRecapRowsFast(sheet);
  } finally {
    lock.releaseLock();
  }
}

function findDateRow(sheet, iso) {
  const lastRow = sheet.getLastRow();
  if (lastRow < START_DATE_ROW) return -1;
  const colA = sheet.getRange(START_DATE_ROW, 1, lastRow - START_DATE_ROW + 1, 1).getValues();
  for (let i = 0; i < colA.length; i++) {
    if (normalizeDateStr(colA[i][0], TIMEZONE) === iso) return START_DATE_ROW + i;
  }
  return -1;
}

function handlePing() {
  return jsonResponse({ ok: true, version: VERSION, ts: new Date().toISOString() });
}

function handleGetToday(e) {
  const p = (e && e.parameter) ? e.parameter : {};
  const now = new Date();
  const target = normalizeDateStr(p.date || Utilities.formatDate(now, TIMEZONE, "yyyy-MM-dd"), TIMEZONE);

  const cache = CacheService.getScriptCache();
  const key = "today_" + target;
  if (!p.names) {
    const hit = cache.get(key);
    if (hit) return ContentService.createTextOutput(hit).setMimeType(ContentService.MimeType.JSON);
  }

  const roster = parseRosterNamesParam(p.names || p.roster || "");
  const sheet = getOrCreateAttendanceSheet();
  const mp = getMonthPartsInTz(now, TIMEZONE);

  const lock = LockService.getScriptLock();
  if (lock.tryLock(10000)) {
    try {
      if (isSheetEmptyOrDifferentMonth(sheet, mp)) {
        if (roster.length > 0) ensureMonthlyMatrixSheet(sheet, now, roster);
      } else if (roster.length > 0) {
        ensureColumnsFast(sheet, roster);
      }
      if (!isSheetEmptyOrDifferentMonth(sheet, mp)) updateRecapRowsFast(sheet);
    } finally {
      lock.releaseLock();
    }
  }

  const records = [];
  const rowIdx = findDateRow(sheet, target);
  if (rowIdx > 0) {
    const lastCol = Math.max(sheet.getLastColumn(), 1);
    if (lastCol >= 2) {
      const names = sheet.getRange(HEADER_ROW, 2, 1, lastCol - 1).getValues()[0];
      const cells = sheet.getRange(rowIdx, 2, 1, lastCol - 1);
      const vals = cells.getValues()[0];
      const bgs = cells.getBackgrounds()[0];
      for (let c = 0; c < vals.length; c++) {
        const t = normalizeTimeStr(vals[c], TIMEZONE);
        if (!t) continue;
        records.push({ date: target, time: t, id: "", name: String(names[c] || "").trim(), uid: "", status: isRedHex(bgs[c]) ? "LATE" : "ON_TIME" });
      }
    }
  }

  const body = JSON.stringify({ ok: true, date: target, count: records.length, records: records });
  cache.put(key, body, 15);
  return ContentService.createTextOutput(body).setMimeType(ContentService.MimeType.JSON);
}

function handleSubmitBatch(e) {
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(15000)) return jsonResponse({ ok: false, error: "SHEET_BUSY" });

  try {
    let payload = {};
    try { payload = JSON.parse(String((e && e.parameter && e.parameter.d) || "{}")); } catch (_) {}

    let records = Array.isArray(payload.records) ? payload.records : [];
    if (!records.length) return jsonResponse({ ok: false, error: "records kosong" });
    if (records.length > 12) records = records.slice(0, 12);

    const now = new Date();
    const today = Utilities.formatDate(now, TIMEZONE, "yyyy-MM-dd");
    const roster = parseRosterNamesParam(payload.names || "");

    const sheet = getOrCreateAttendanceSheet();
    ensureMonthlyMatrixSheet(sheet, now, String(records[0].name || "Personil 1").trim());

    const names = [];
    for (let i = 0; i < records.length; i++) names.push(String(records[i].name || ""));
    for (let i = 0; i < roster.length; i++) names.push(roster[i]);
    const colMap = ensureColumnsFast(sheet, names);

    const rowIdx = findDateRow(sheet, today);
    if (rowIdx < 0) return jsonResponse({ ok: false, error: "Baris tanggal tidak ditemukan" });

    const lastCol = Math.max(sheet.getLastColumn(), 2);
    const rowVals = sheet.getRange(rowIdx, 2, 1, lastCol - 1).getValues()[0];
    const rowBgs = sheet.getRange(rowIdx, 2, 1, lastCol - 1).getBackgrounds()[0];

    const results = [];
    const touched = {};

    for (let i = 0; i < records.length; i++) {
      const r = records[i];
      const key = String(r.name || r.id || r.uid || "").trim();
      const col = colMap[key.toLowerCase()];
      if (!col || col < 2) { results.push({ key: key, ok: false, error: "kolom tidak ada" }); continue; }

      const existing = normalizeTimeStr(rowVals[col - 2], TIMEZONE);
      if (existing) { results.push({ key: key, ok: true, duplicate: true, time: existing }); continue; }

      const t = normalizeTimeStr(r.time, TIMEZONE) || Utilities.formatDate(now, TIMEZONE, "HH:mm:ss");
      const late = String(r.status || "").toUpperCase() === "LATE";

      rowVals[col - 2] = t;
      rowBgs[col - 2] = late ? COLOR_LATE_BG : COLOR_ONTIME_BG;
      touched[col] = late;
      results.push({ key: key, ok: true, duplicate: false, time: t, status: late ? "LATE" : "ON_TIME" });
    }

    const keys = Object.keys(touched);
    if (keys.length > 0) {
      sheet.getRange(rowIdx, 2, 1, lastCol - 1)
        .setValues([rowVals]).setBackgrounds([rowBgs]).setNumberFormat("@");

      for (let k = 0; k < keys.length; k++) {
        const c = Number(keys[k]);
        sheet.getRange(rowIdx, c)
          .setFontColor(touched[c] ? COLOR_LATE_FG : COLOR_ONTIME_FG)
          .setFontWeight("bold").setFontFamily("Arial").setFontSize(10)
          .setHorizontalAlignment("center").setVerticalAlignment("middle");
        updateRecapColumnFast(sheet, c);
      }
    }

    return jsonResponse({ ok: true, date: today, count: results.length, results: results });
  } catch (err) {
    return jsonResponse({ ok: false, error: String(err) });
  } finally {
    lock.releaseLock();
  }
}

function handleRecordAttendance(e) {
  const p = (e && e.parameter) ? e.parameter : {};
  const id = String(p.id || "").trim();
  const name = String(p.name || "").trim();
  const uid = String(p.uid || "").trim().toUpperCase();
  const status = String(p.status || "ON_TIME").trim().toUpperCase();

  if (!id && !uid && !name) return jsonResponse({ ok: false, error: "Parameter id, uid, atau name wajib diisi" });

  const lock = LockService.getScriptLock();
  if (!lock.tryLock(15000)) return jsonResponse({ ok: false, error: "SHEET_BUSY" });

  try {
    const now = new Date();
    const today = Utilities.formatDate(now, TIMEZONE, "yyyy-MM-dd");
    const timeStr = normalizeTimeStr(p.time, TIMEZONE) || Utilities.formatDate(now, TIMEZONE, "HH:mm:ss");
    const displayName = name || id || uid;

    const roster = parseRosterNamesParam(p.names || "");
    const sheet = getOrCreateAttendanceSheet();
    ensureMonthlyMatrixSheet(sheet, now, roster.length > 0 ? roster[0] : displayName);
    if (roster.length > 0) ensureColumnsFast(sheet, roster);

    const rowIdx = findDateRow(sheet, today);
    const colIdx = ensurePersonColumnFast(sheet, displayName);
    if (colIdx > 0) refreshBanner(sheet);
    if (rowIdx < 0 || colIdx < 2) return jsonResponse({ ok: false, error: "Baris/kolom tidak ditemukan" });

    const cell = sheet.getRange(rowIdx, colIdx);
    const existing = parseCellAttendance(cell);
    if (existing) {
      updateRecapColumnFast(sheet, colIdx);
      return jsonResponse({ ok: true, duplicate: true, date: today, time: existing.time, id: id, name: displayName, uid: uid, status: existing.status });
    }

    const late = status === "LATE";
    cell.setValue(timeStr).setNumberFormat("@").setFontWeight("bold")
      .setHorizontalAlignment("center").setVerticalAlignment("middle")
      .setBackground(late ? COLOR_LATE_BG : COLOR_ONTIME_BG)
      .setFontColor(late ? COLOR_LATE_FG : COLOR_ONTIME_FG);

    updateRecapColumnFast(sheet, colIdx);

    return jsonResponse({ ok: true, duplicate: false, date: today, time: timeStr, id: id, name: displayName, uid: uid, status: late ? "LATE" : "ON_TIME" });
  } catch (err) {
    return jsonResponse({ ok: false, error: String(err) });
  } finally {
    lock.releaseLock();
  }
}

function doGet(e) {
  try {
    const action = (e && e.parameter && e.parameter.action) ? String(e.parameter.action).trim().toLowerCase() : "";
    if (action === "ping") return handlePing();
    if (action === "get_today") return handleGetToday(e);
    if (action === "submit_batch") return handleSubmitBatch(e);
    return handleRecordAttendance(e);
  } catch (err) {
    return jsonResponse({ ok: false, error: String(err) });
  }
}

function doPost(e) {
  return doGet(e);
}