#pragma once

// Embedded UI served by the ESP32.
// The UI uses AJAX polling so that a page refresh does not stop the measurement process.

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Battery Load Test Monitoring System</title>
  <style>
    :root {
      --bg: #0b1220;
      --panel: #101a2e;
      --panel2: #0f172a;
      --text: #e6edf7;
      --muted: #a9b4c6;
      --accent: #4f8cff;
      --danger: #ff4d4d;
      --ok: #2bd576;
      --warn: #ffb020;
      --border: rgba(255,255,255,0.10);
    }

    * { box-sizing: border-box; }
    body {
      margin: 0;
      font-family: ui-sans-serif, system-ui, -apple-system, Segoe UI, Roboto, Helvetica, Arial, "Apple Color Emoji", "Segoe UI Emoji";
      color: var(--text);
      background: radial-gradient(1200px 800px at 10% 0%, #132045 0%, var(--bg) 60%);
    }

    header {
      padding: 18px 16px;
      border-bottom: 1px solid var(--border);
      background: linear-gradient(180deg, rgba(255,255,255,0.06), rgba(255,255,255,0.00));
      position: sticky;
      top: 0;
      backdrop-filter: blur(8px);
      z-index: 2;
    }

    .container { max-width: 1100px; margin: 0 auto; padding: 16px; }

    .title {
      display: flex;
      align-items: baseline;
      gap: 12px;
      flex-wrap: wrap;
    }

    .title h1 { margin: 0; font-size: 18px; letter-spacing: 0.2px; }
    .title .sub { color: var(--muted); font-size: 13px; }

    .grid {
      display: grid;
      grid-template-columns: 1fr;
      gap: 14px;
      margin-top: 16px;
    }

    @media (min-width: 900px) {
      .grid { grid-template-columns: 420px 1fr; align-items: start; }
    }

    .card {
      background: linear-gradient(180deg, rgba(255,255,255,0.06), rgba(255,255,255,0.02));
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 14px;
      box-shadow: 0 8px 30px rgba(0,0,0,0.35);
    }

    .card h2 { margin: 0 0 10px 0; font-size: 14px; color: var(--muted); font-weight: 600; }

    label { display: block; font-size: 12px; color: var(--muted); margin-bottom: 6px; }

    select, input {
      width: 100%;
      padding: 10px 10px;
      border-radius: 10px;
      border: 1px solid var(--border);
      background: rgba(15, 23, 42, 0.8);
      color: var(--text);
      outline: none;
    }

    .row { display: grid; grid-template-columns: 1fr; gap: 10px; }
    @media (min-width: 900px) { .row { grid-template-columns: 1fr 1fr; } }

    .btnbar {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
      margin-top: 12px;
    }

    .btnbar-2 {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
      margin-top: 10px;
    }

    button {
      padding: 10px 12px;
      border-radius: 12px;
      border: 1px solid var(--border);
      background: rgba(79, 140, 255, 0.18);
      color: var(--text);
      cursor: pointer;
      font-weight: 600;
    }

    button:hover { filter: brightness(1.07); }
    button:disabled { opacity: 0.55; cursor: not-allowed; }

    .danger { background: rgba(255, 77, 77, 0.14); }
    .neutral { background: rgba(255,255,255,0.08); }

    .status {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      margin-top: 12px;
      padding: 10px;
      border-radius: 12px;
      border: 1px solid var(--border);
      background: rgba(15,23,42,0.55);
      color: var(--muted);
      font-size: 13px;
    }

    .pill {
      padding: 4px 10px;
      border-radius: 999px;
      border: 1px solid var(--border);
      font-weight: 700;
      color: var(--text);
      background: rgba(255,255,255,0.06);
    }

    .pill.idle { border-color: rgba(79,140,255,0.45); }
    .pill.running { border-color: rgba(43,213,118,0.65); }
    .pill.stopped { border-color: rgba(255,176,32,0.65); }
    .pill.completed { border-color: rgba(79,140,255,0.65); }

    table {
      width: 100%;
      border-collapse: collapse;
      overflow: hidden;
      border-radius: 12px;
      border: 1px solid var(--border);
      background: rgba(15,23,42,0.55);
    }

    thead th {
      text-align: left;
      font-size: 12px;
      color: var(--muted);
      padding: 10px;
      border-bottom: 1px solid var(--border);
      background: rgba(255,255,255,0.04);
      position: sticky;
      top: 64px;
      z-index: 1;
    }

    tbody td {
      padding: 10px;
      border-bottom: 1px solid rgba(255,255,255,0.06);
      font-size: 13px;
    }

    tbody tr:hover td { background: rgba(255,255,255,0.03); }

    .meta {
      display: flex;
      gap: 12px;
      flex-wrap: wrap;
      margin-top: 10px;
      color: var(--muted);
      font-size: 12px;
    }

    .toast {
      margin-top: 10px;
      color: var(--muted);
      font-size: 12px;
    }

    a {
      color: var(--accent);
      text-decoration: none;
    }
  </style>
</head>
<body>
  <header>
    <div class="container">
      <div class="title">
        <h1>Battery Load Test Monitoring System</h1>
        <div class="sub">ESP32 • 16-channel DEMUX • LittleFS CSV</div>
      </div>
    </div>
  </header>

  <div class="container">
    <div class="grid">
      <div class="card">
        <h2>Controls</h2>

        <div class="row">
          <div>
            <label for="battery">Battery</label>
            <select id="battery"></select>
          </div>
          <div>
            <label for="interval">Interval (seconds)</label>
            <select id="interval"></select>
          </div>
        </div>

        <div style="margin-top: 10px;">
          <label for="iterations">Iterations</label>
          <input id="iterations" type="number" min="1" step="1" value="100" />
        </div>

        <div class="btnbar">
          <button id="start">Start</button>
          <button id="abort" class="danger">Abort</button>
        </div>

        <div class="btnbar-2">
          <button id="clear" class="danger">Clear</button>
          <button id="export" class="neutral">Export CSV</button>
        </div>

        <div class="btnbar-2">
          <button id="copy" class="neutral">Copy</button>
          <div></div>
        </div>

        <div class="status">
          <div>System Status</div>
          <div id="statusPill" class="pill idle">IDLE</div>
        </div>

        <div class="meta">
          <div><span style="color: var(--text); font-weight: 700;">Progress:</span> <span id="progress">-</span></div>
          <div><span style="color: var(--text); font-weight: 700;">Active Battery:</span> <span id="activeBattery">-</span></div>
          <div><span style="color: var(--text); font-weight: 700;">Interval:</span> <span id="activeInterval">-</span></div>
        </div>

        <div id="toast" class="toast"></div>
      </div>

      <div class="card">
        <h2>Live Table</h2>
        <div style="max-height: 520px; overflow: auto; border-radius: 12px;">
          <table>
            <thead>
              <tr>
                <th style="width: 120px;">Battery</th>
                <th style="width: 100px;">Iteration</th>
                <th style="width: 120px;">Voltage</th>
                <th>Timestamp</th>
              </tr>
            </thead>
            <tbody id="tbody"></tbody>
          </table>
        </div>
      </div>
    </div>
  </div>

<script>
  const $ = (id) => document.getElementById(id);

  function setToast(msg) {
    $("toast").textContent = msg || "";
  }

  function setStatus(status) {
    const pill = $("statusPill");
    const s = (status || "Idle").toLowerCase();

    pill.classList.remove("idle", "running", "stopped", "completed");
    pill.classList.add(s);
    pill.textContent = (status || "Idle").toUpperCase();
  }

  function populateSelectors() {
    const batt = $("battery");
    batt.innerHTML = "";
    for (let i = 1; i <= 16; i++) {
      const o = document.createElement("option");
      o.value = i;
      o.textContent = `Battery ${i}`;
      batt.appendChild(o);
    }

    const interval = $("interval");
    interval.innerHTML = "";
    for (let i = 1; i <= 10; i++) {
      const o = document.createElement("option");
      o.value = i;
      o.textContent = `${i}`;
      interval.appendChild(o);
    }

    batt.value = "1";
    interval.value = "1";
  }

  function renderTable(rows) {
    const tb = $("tbody");
    tb.innerHTML = "";

    for (const r of rows) {
      const tr = document.createElement("tr");
      const td1 = document.createElement("td");
      const td2 = document.createElement("td");
      const td3 = document.createElement("td");
      const td4 = document.createElement("td");

      td1.textContent = r.battery;
      td2.textContent = r.iteration;
      td3.textContent = r.voltage;
      td4.textContent = r.timestamp;

      tr.appendChild(td1);
      tr.appendChild(td2);
      tr.appendChild(td3);
      tr.appendChild(td4);
      tb.appendChild(tr);
    }
  }

  async function apiGet(path) {
    const res = await fetch(path, { cache: "no-store" });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    return res.json();
  }

  async function apiPost(path, payload) {
    const res = await fetch(path, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: payload ? JSON.stringify(payload) : "{}",
      cache: "no-store",
    });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    return res.json();
  }

  async function refreshStatusAndData() {
    try {
      const st = await apiGet("/api/status");
      setStatus(st.status);

      $("progress").textContent = `${st.current_iteration}/${st.total_iterations}`;
      $("activeBattery").textContent = st.battery_label || "-";
      $("activeInterval").textContent = st.interval_sec ? `${st.interval_sec}s` : "-";

      // If running, lock controls to prevent accidental changes.
      const isRunning = (st.status || "").toLowerCase() === "running";
      $("battery").disabled = isRunning;
      $("interval").disabled = isRunning;
      $("iterations").disabled = isRunning;
      $("start").disabled = isRunning;

      const rows = await apiGet("/api/recent?limit=60");
      renderTable(rows.rows || []);
    } catch (e) {
      setToast("Disconnected / server not reachable");
    }
  }

  async function doStart() {
    setToast("");
    const battery = parseInt($("battery").value, 10);
    const interval = parseInt($("interval").value, 10);
    const iterations = parseInt($("iterations").value, 10) || 100;

    try {
      const r = await apiPost("/api/start", {
        battery_id: battery,
        interval_sec: interval,
        iterations: iterations,
      });

      if (!r.ok) {
        setToast(r.error || "Failed to start");
        return;
      }

      setToast("Measurement started");
      await refreshStatusAndData();
    } catch (e) {
      setToast("Start failed");
    }
  }

  async function doAbort() {
    setToast("");
    try {
      const r = await apiPost("/api/abort");
      if (!r.ok) {
        setToast(r.error || "Abort failed");
        return;
      }

      // Reset UI controls (does not clear LittleFS).
      $("battery").value = "1";
      $("interval").value = "1";
      $("iterations").value = "100";
      setToast("Aborted");
      await refreshStatusAndData();
    } catch (e) {
      setToast("Abort failed");
    }
  }

  async function doClear() {
    setToast("");
    if (!confirm("Clear CSV data stored in LittleFS?")) return;

    try {
      const r = await apiPost("/api/clear");
      if (!r.ok) {
        setToast(r.error || "Clear failed");
        return;
      }
      setToast("CSV cleared");
      await refreshStatusAndData();
    } catch (e) {
      setToast("Clear failed");
    }
  }

  async function doCopy() {
    const rows = Array.from(document.querySelectorAll("#tbody tr")).map(tr =>
      Array.from(tr.querySelectorAll("td")).map(td => td.textContent)
    );

    const csv = ["Battery\tIteration\tVoltage\tTimestamp"].concat(
      rows.map(r => r.join("\t"))
    ).join("\n");

    try {
      await navigator.clipboard.writeText(csv);
      setToast("Copied live table to clipboard");
    } catch (e) {
      setToast("Copy failed (browser permissions)");
    }
  }

  function doExport() {
    window.location.href = "/export.csv";
  }

  populateSelectors();

  $("start").addEventListener("click", doStart);
  $("abort").addEventListener("click", doAbort);
  $("clear").addEventListener("click", doClear);
  $("copy").addEventListener("click", doCopy);
  $("export").addEventListener("click", doExport);

  refreshStatusAndData();
  setInterval(refreshStatusAndData, 1200);
</script>
</body>
</html>
)rawliteral";
