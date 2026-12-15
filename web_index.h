#pragma once
#include <Arduino.h>

static const char WEB_INDEX[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Panel Enroll &amp; Setting - ESP32</title>
  <link rel="stylesheet" href="style.css">
  <script>window.WS_TOKEN = "%%WS_TOKEN%%";</script>
</head>
<body>
  <div class="container">
    <header class="topbar">
      <div>
        <h1>Absensi IoT Controller</h1>
        <p class="subtitle">Personil, Jadwal, Waktu LCD, Server, Berkas, dan Wi-Fi</p>
      </div>
      <div class="status-pill" id="wsStatus">Menghubungkan WebSocket...</div>
    </header>

    <div class="notice-bar" id="noticeBox" style="display: none;"></div>
    <div class="alert-bar" id="alertBox" style="display: none;"></div>

    <nav class="tabs">
      <button class="tab-btn active" data-tab="personnelTab">Personil &amp; UID</button>
      <button class="tab-btn" data-tab="scheduleTab">Jadwal Absen</button>
      <button class="tab-btn" data-tab="timingTab">Waktu &amp; Tampilan</button>
      <button class="tab-btn" data-tab="serverTab">Server</button>
      <button class="tab-btn" data-tab="filesTab">Berkas</button>
      <button class="tab-btn" data-tab="wifiTab">Setting Wi-Fi</button>
    </nav>

    <section id="personnelTab" class="tab-content active">
      <div class="card">
        <div class="card-header">
          <h2>UID Terdeteksi Terbaru</h2>
          <div class="popup-actions">
            <button type="button" class="btn btn-secondary" id="virtualScanBtn">Simulasi Tap</button>
            <button type="button" class="btn btn-secondary" id="clearUidBtn">Bersihkan</button>
          </div>
        </div>
        <div class="uid-box" id="latestUidBox">Tempelkan kartu/tag ke RC522...</div>
        <p class="hint">Simulasi Tap menjalankan proses absensi seperti tap fisik. Hanya berguna saat mode absensi (AP mati) atau untuk menguji jadwal.</p>
      </div>

      <div class="card">
        <div class="card-header">
          <h2 id="formTitle">Tambah / Edit Personil</h2>
          <button type="button" class="btn btn-secondary" id="resetFormBtn">Reset Form</button>
        </div>
        <form id="personnelForm">
          <input type="hidden" id="editId">
          <div class="form-group">
            <label for="personName">Nama Personil</label>
            <input type="text" id="personName" placeholder="Contoh: Budi Santoso" required>
          </div>
          <div class="form-group">
            <label for="personUids">Daftar UID (pisahkan dengan koma atau titik koma)</label>
            <div class="uid-input-row">
              <input type="text" id="personUids" placeholder="Contoh: 04A1B2C3; 11223344">
              <button type="button" class="btn btn-secondary" id="useLatestUidBtn">Pakai UID Terbaru</button>
            </div>
          </div>
          <button type="submit" class="btn btn-primary">Simpan ke LittleFS</button>
        </form>
      </div>

      <div class="card">
        <div class="card-header">
          <h2>Daftar Personil Tersimpan</h2>
          <span class="badge" id="personnelCount">0 data</span>
        </div>
        <div id="personnelList" class="list-grid"></div>
      </div>
    </section>

    <section id="scheduleTab" class="tab-content">
      <div class="card">
        <div class="card-header">
          <div>
            <h2>Jadwal &amp; Toleransi Keterlambatan</h2>
            <p class="hint">Contoh: Mulai 09:00 s/d Akhir 09:05 (toleran), Terlambat 09:06 s/d 21:00.</p>
          </div>
          <button type="button" class="btn btn-primary" id="saveScheduleBtn">Simpan Jadwal</button>
        </div>
        <div id="scheduleList" class="schedule-grid"></div>
      </div>
    </section>

    <section id="timingTab" class="tab-content">
      <div class="card">
        <div class="card-header">
          <div>
            <h2>Interval &amp; Durasi (ms)</h2>
            <p class="hint">Interval fetch Sheet, interval kirim antrean, polling boot, tahan LCD, kecepatan running text.</p>
          </div>
        </div>
        <form id="timingForm">
          <div class="timing-grid-2">
            <div class="form-group">
              <label for="syncIntervalMs">Fetch Interval (ms)</label>
              <input type="number" id="syncIntervalMs" min="1000" max="3600000" step="500" value="60000" required>
              <small class="hint">Default: 60000</small>
            </div>
            <div class="form-group">
              <label for="postIntervalMs">Kirim Antrean Interval (ms)</label>
              <input type="number" id="postIntervalMs" min="1000" max="600000" step="500" value="5000" required>
              <small class="hint">Default: 5000</small>
            </div>
            <div class="form-group">
              <label for="bootPollMs">Boot Poll Interval (ms)</label>
              <input type="number" id="bootPollMs" min="200" max="60000" step="50" value="1000" required>
              <small class="hint">Default: 1000</small>
            </div>
            <div class="form-group">
              <label for="lcdStatusHoldMs">LCD Status Hold (ms)</label>
              <input type="number" id="lcdStatusHoldMs" min="500" max="60000" step="100" value="6000" required>
              <small class="hint">Default: 6000</small>
            </div>
            <div class="form-group">
              <label for="marqueeStepMs">Marquee Step (ms)</label>
              <input type="number" id="marqueeStepMs" min="80" max="5000" step="10" value="380" required>
              <small class="hint">Default: 380</small>
            </div>
          </div>

          <hr class="section-divider">

          <div class="form-group">
            <label for="idleTopText">Teks Baris Atas (Kosong = Hari &amp; Tanggal)</label>
            <input type="text" id="idleTopText" placeholder="Kosongkan untuk tanggal, atau isi running text atas">
          </div>
          <div class="form-group">
            <label for="idleBottomText">Teks Baris Bawah (Kosong = Jam Berjalan)</label>
            <input type="text" id="idleBottomText" placeholder="Kosongkan untuk jam, atau isi running text bawah">
          </div>

          <hr class="section-divider">

          <div class="form-group">
            <label for="unknownUidTopText">Teks Atas UID Tidak Dikenal</label>
            <input type="text" id="unknownUidTopText" placeholder="Contoh: Tidak terdaftar">
          </div>
          <div class="form-group">
            <label for="unknownUidBottomText">Teks Bawah UID Tidak Dikenal (Kosong = Jam)</label>
            <input type="text" id="unknownUidBottomText" placeholder="Kosongkan untuk jam otomatis">
          </div>

          <button type="submit" class="btn btn-primary">Simpan Waktu &amp; Tampilan</button>
        </form>
      </div>
    </section>

    <section id="serverTab" class="tab-content">
      <div class="card">
        <div class="card-header">
          <div>
            <h2>URL Server Apps Script</h2>
            <p class="hint">Tempel URL deployment yang berakhiran /exec. Bisa diganti kapan saja tanpa compile ulang.</p>
          </div>
          <span class="badge" id="serverStatus">-</span>
        </div>
        <form id="serverForm">
          <div class="form-group">
            <label for="serverUrl">URL Web App</label>
            <input type="text" id="serverUrl" placeholder="https://script.google.com/macros/s/AKfy.../exec" required>
          </div>
          <button type="submit" class="btn btn-primary">Simpan URL</button>
        </form>
      </div>

      <div class="card">
        <div class="card-header"><h2>Catatan</h2></div>
        <p class="hint">
          Setelah mengubah Code.gs di Apps Script, selalu buat <strong>deployment versi baru</strong>,
          lalu tempel URL barunya di sini. URL lama tetap menjalankan kode lama.
        </p>
      </div>
    </section>

    <section id="filesTab" class="tab-content">
      <div class="card">
        <div class="card-header">
          <div>
            <h2>Berkas LittleFS</h2>
            <p class="hint">Unduh untuk diedit di komputer, lalu unggah kembali. Perubahan langsung diterapkan.</p>
          </div>
          <button type="button" class="btn btn-secondary" id="refreshFilesBtn">Muat Ulang</button>
        </div>
        <div id="fileList"></div>
        <p class="hint" id="fsUsage"></p>
      </div>

      <div class="card">
        <div class="card-header">
          <div>
            <h2>Editor personnel.json</h2>
            <p class="hint">Tambah, ubah, atau hapus entri lalu simpan. Personil langsung dimuat ulang.</p>
          </div>
          <div class="popup-actions">
            <button type="button" class="btn btn-secondary" id="loadEditorBtn">Muat</button>
            <button type="button" class="btn btn-primary" id="saveEditorBtn">Simpan</button>
          </div>
        </div>
        <textarea id="editor" spellcheck="false" placeholder='{ "personnel": [] }'></textarea>
        <p class="hint" id="editorStatus"></p>
      </div>

      <div class="card">
        <div class="card-header"><h2>Unggah Berkas</h2></div>
        <div class="form-group">
          <label for="uploadTarget">Tujuan</label>
          <select id="uploadTarget">
            <option value="/personnel.json">/personnel.json</option>
            <option value="/schedule.json">/schedule.json</option>
            <option value="/timing.json">/timing.json</option>
            <option value="/server.json">/server.json</option>
            <option value="/wifi.json">/wifi.json</option>
            <option value="/pending_logs.json">/pending_logs.json</option>
            <option value="/today_attendance.json">/today_attendance.json</option>
          </select>
        </div>
        <div class="form-group">
          <label for="uploadFile">Berkas dari komputer</label>
          <input type="file" id="uploadFile">
        </div>
        <button type="button" class="btn btn-primary" id="uploadBtn">Unggah</button>
        <p class="hint">Batas 24 KB per berkas. Harus JSON valid.</p>
      </div>
    </section>

    <section id="wifiTab" class="tab-content">
      <div class="card">
        <div class="card-header"><h2>Konfigurasi Wi-Fi STA (Mode Absensi)</h2></div>
        <form id="wifiStaForm">
          <div class="form-group">
            <label for="wifiStaSsid">SSID Wi-Fi STA</label>
            <input type="text" id="wifiStaSsid" placeholder="Contoh: Dzakie 4G" required>
          </div>
          <div class="form-group">
            <label for="wifiStaPass">Password Wi-Fi STA</label>
            <div class="input-with-eye">
              <input type="password" id="wifiStaPass" placeholder="Kosongkan jika open Wi-Fi">
              <button type="button" class="eye-btn" data-target="wifiStaPass">Lihat</button>
            </div>
          </div>
          <button type="submit" class="btn btn-primary">Simpan Wi-Fi STA</button>
        </form>
      </div>

      <div class="card">
        <div class="card-header"><h2>Konfigurasi Wi-Fi AP (Mode Enroll)</h2></div>
        <form id="wifiApForm">
          <div class="form-group">
            <label for="wifiApSsid">SSID Wi-Fi AP</label>
            <input type="text" id="wifiApSsid" placeholder="Contoh: Absensi-Enroll" required>
          </div>
          <div class="form-group">
            <label for="wifiApPass">Password Wi-Fi AP (minimal 8 karakter)</label>
            <div class="input-with-eye">
              <input type="password" id="wifiApPass" minlength="8" placeholder="Minimal 8 karakter">
              <button type="button" class="eye-btn" data-target="wifiApPass">Lihat</button>
            </div>
          </div>
          <button type="submit" class="btn btn-primary">Simpan Wi-Fi AP</button>
        </form>
        <p class="hint">Menyimpan AP akan me-restart jaringan. Panel akan menyambung ulang otomatis.</p>
      </div>
    </section>
  </div>

  <div class="popup-backdrop" id="savedPopupBackdrop" aria-hidden="true">
    <div class="popup-card" role="dialog" aria-modal="true">
      <div class="popup-title" id="savedPopupTitle">Disimpan</div>
      <div class="popup-msg" id="savedPopupMsg">Data berhasil disimpan.</div>
      <button type="button" class="btn btn-primary" id="savedPopupOkBtn">OK</button>
    </div>
  </div>

  <div class="popup-backdrop" id="deleteConfirmBackdrop" aria-hidden="true">
    <div class="popup-card" role="dialog" aria-modal="true">
      <div class="popup-title popup-title-danger" id="deleteConfirmTitle">Konfirmasi Hapus</div>
      <div class="popup-msg" id="deleteConfirmMsg">Yakin ingin menghapus data personil ini?</div>
      <div class="popup-actions">
        <button type="button" class="btn btn-secondary" id="deleteCancelBtn">Batal</button>
        <button type="button" class="btn btn-danger" id="deleteConfirmBtn">Ya, Hapus</button>
      </div>
    </div>
  </div>

  <script src="app.js"></script>
</body>
</html>
)=====";
