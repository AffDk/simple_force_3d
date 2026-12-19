#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

/* ======================================================================
   FSR Force Sensor Web Interface - ESP32 WROOM-32
   Pins (all ADC1, safe to use with WiFi):
     X1 -> GPIO32
     X2 -> GPIO35
     Y1 -> GPIO34
     Y2 -> GPIO39
     Z  -> GPIO36
   ====================================================================== */

const char* AP_SSID = "uStepper-Force";
const char* AP_PASS = nullptr; // open AP

const int PIN_X1 = 32;
const int PIN_X2 = 35;
const int PIN_Y1 = 34;
const int PIN_Y2 = 39;
const int PIN_Z  = 36;

const int FILTER_SIZE = 12;
const int ADC_CENTER = 2048;   // mid-scale for centered bars
const int ADC_MAX    = 4095;

// ---------------- Moving average filter ----------------
class MovingAverage {
public:
  MovingAverage(int size) : _size(size), _index(0), _count(0), _sum(0) {
    _buffer = new int[_size];
    for (int i = 0; i < _size; i++) _buffer[i] = 0;
  }
  ~MovingAverage() { delete[] _buffer; }
  int add(int value) {
    _sum -= _buffer[_index];
    _buffer[_index] = value;
    _sum += value;
    _index = (_index + 1) % _size;
    if (_count < _size) _count++;
    return (int)(_sum / _count);
  }
  int value() { return _count ? (int)(_sum / _count) : 0; }
private:
  int*  _buffer;
  int   _size;
  int   _index;
  int   _count;
  long  _sum;
};

MovingAverage filtX1(FILTER_SIZE);
MovingAverage filtX2(FILTER_SIZE);
MovingAverage filtY1(FILTER_SIZE);
MovingAverage filtY2(FILTER_SIZE);
MovingAverage filtZ (FILTER_SIZE);

// Offsets (set by "Remove Offsets" button)
int offX1 = 0, offX2 = 0, offY1 = 0, offY2 = 0, offZ = 0;
bool offsetsActive = false;

int readAdc(int pin) {
  return analogRead(pin);
}

WebServer server(80);

// ---------------- JSON API ----------------
void handleApi() {
  int rX1 = filtX1.add(readAdc(PIN_X1));
  int rX2 = filtX2.add(readAdc(PIN_X2));
  int rY1 = filtY1.add(readAdc(PIN_Y1));
  int rY2 = filtY2.add(readAdc(PIN_Y2));
  int rZ  = filtZ .add(readAdc(PIN_Z));

  int vX1 = offsetsActive ? rX1 - offX1 : rX1;
  int vX2 = offsetsActive ? rX2 - offX2 : rX2;
  int vY1 = offsetsActive ? rY1 - offY1 : rY1;
  int vY2 = offsetsActive ? rY2 - offY2 : rY2;
  int vZ  = offsetsActive ? rZ  - offZ  : rZ;

  int xDiff = vX1 - vX2;
  int yDiff = vY2 - vY1;

  String json = "{";
  json += "\"x1\":" + String(vX1) + ",";
  json += "\"x2\":" + String(vX2) + ",";
  json += "\"y1\":" + String(vY1) + ",";
  json += "\"y2\":" + String(vY2) + ",";
  json += "\"z\":"  + String(vZ)  + ",";
  json += "\"rawX1\":" + String(rX1) + ",";
  json += "\"rawX2\":" + String(rX2) + ",";
  json += "\"rawY1\":" + String(rY1) + ",";
  json += "\"rawY2\":" + String(rY2) + ",";
  json += "\"rawZ\":"  + String(rZ)  + ",";
  json += "\"xDiff\":" + String(xDiff) + ",";
  json += "\"yDiff\":" + String(yDiff) + ",";
  json += "\"zRaw\":" + String(vZ) + ",";
  json += "\"offsetsActive\":" + String(offsetsActive ? "true" : "false") + ",";
  json += "\"adcCenter\":" + String(ADC_CENTER) + ",";
  json += "\"adcMax\":" + String(ADC_MAX);
  json += "}";

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

// ---------------- Remove offsets ----------------
void handleRemoveOffsets() {
  offX1 = filtX1.value();
  offX2 = filtX2.value();
  offY1 = filtY1.value();
  offY2 = filtY2.value();
  offZ  = filtZ .value();
  offsetsActive = true;
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain", "offsets removed");
}

// ---------------- Clear offsets ----------------
void handleClearOffsets() {
  offX1 = offX2 = offY1 = offY2 = offZ = 0;
  offsetsActive = false;
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain", "offsets cleared");
}

// ---------------- Root page (embedded web app) ----------------
const char HTML_PAGE[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>FSR Force Sensor Monitor</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
    background: #0f172a;
    color: #e2e8f0;
    padding: 16px;
  }
  h1 { font-size: 1.25rem; margin-bottom: 12px; display: flex; align-items: center; gap: 10px; }
  .dot { width: 10px; height: 10px; border-radius: 50%; background: #22c55e; box-shadow: 0 0 8px #22c55e; animation: blink 1.2s infinite; }
  @keyframes blink { 0%,100%{opacity:1} 50%{opacity:0.4} }
  .status { font-size: 0.85rem; color: #94a3b8; margin-bottom: 16px; }
  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(140px, 1fr)); gap: 12px; margin-bottom: 20px; }
  .card {
    background: #1e293b;
    border-radius: 12px;
    padding: 14px;
    text-align: center;
    border: 1px solid #334155;
  }
  .card .label { font-size: 0.75rem; text-transform: uppercase; letter-spacing: 0.05em; color: #94a3b8; margin-bottom: 6px; }
  .card .value { font-size: 1.75rem; font-variant-numeric: tabular-nums; font-weight: 700; color: #f8fafc; }
  .card .raw { font-size: 0.8rem; color: #64748b; margin-top: 4px; }
  .diff-row { display: grid; grid-template-columns: repeat(auto-fit, minmax(160px, 1fr)); gap: 12px; margin-bottom: 22px; }
  .bar-section { margin-bottom: 22px; }
  .bar-section h2 { font-size: 0.9rem; text-transform: uppercase; letter-spacing: 0.08em; color: #94a3b8; margin-bottom: 10px; display: flex; justify-content: space-between; align-items: center; }
.bar-container { background: #1e293b; border-radius: 6px; width: 50px; height: 260px; position: relative; border: 1px solid #334155; overflow: hidden; display: flex; align-items: flex-end; }
.center-line { position: absolute; left: 0; right: 0; top: 50%; height: 2px; background: #475569; z-index: 1; }
.bar-fill { position: absolute; left: 0; right: 0; z-index: 2; transition: height 0.15s ease; }
.bar-x .bar-fill { background: #3b82f6; }   /* blue */
.bar-y .bar-fill { background: #eab308; }   /* yellow */
.bar-z .bar-fill { background: #f97316; }   /* orange */
.bar-val { font-size: 0.85rem; font-variant-numeric: tabular-nums; color: #cbd5e1; min-height: 1.2em; text-align:center; }
.bar-label { font-size: 0.8rem; font-weight: 700; color: #94a3b8; text-transform: uppercase; letter-spacing: 0.05em; margin-bottom: 4px; text-align:center; }
  .controls { display: flex; flex-direction: column; gap: 12px; background: #1e293b; padding: 16px; border-radius: 12px; border: 1px solid #334155; }
  .ctrl-row { display: flex; gap: 12px; align-items: center; flex-wrap: wrap; }
  button {
    flex: 1 1 180px;
    padding: 10px 16px;
    border: none;
    border-radius: 8px;
    background: #2563eb;
    color: white;
    font-weight: 600;
    cursor: pointer;
    font-size: 0.9rem;
  }
  button:hover { background: #1d4ed8; }
  button:active { transform: scale(0.98); }
  button.secondary { background: #475569; }
  button.secondary:hover { background: #334155; }
  button.danger { background: #dc2626; }
  button.danger:hover { background: #b91c1c; }
  .throttle { flex: 1 1 220px; min-width: 150px; }
  .throttle label { font-size: 0.8rem; color: #94a3b8; }
  .throttle input { width: 100%; accent-color: #2563eb; }
  .hidden { display: none !important; }
</style>
</head>
<body>
  <h1><span class="dot" id="dot"></span>FSR Force Sensor Monitor</h1>
  <div class="status" id="status">Polling ESP32 at <code>192.168.4.1</code> &hellip;</div>

  <div class="grid">
    <div class="card">
      <div class="label">X1 (GPIO32)</div>
      <div class="value" id="vX1">-</div>
      <div class="raw" id="rawX1">raw: -</div>
    </div>
    <div class="card">
      <div class="label">X2 (GPIO35)</div>
      <div class="value" id="vX2">-</div>
      <div class="raw" id="rawX2">raw: -</div>
    </div>
    <div class="card">
      <div class="label">Y1 (GPIO34)</div>
      <div class="value" id="vY1">-</div>
      <div class="raw" id="rawY1">raw: -</div>
    </div>
    <div class="card">
      <div class="label">Y2 (GPIO39)</div>
      <div class="value" id="vY2">-</div>
      <div class="raw" id="rawY2">raw: -</div>
    </div>
    <div class="card">
      <div class="label">Z (GPIO36)</div>
      <div class="value" id="vZ">-</div>
      <div class="raw" id="rawZ">raw: -</div>
    </div>
  </div>

  <div class="diff-row">
    <div class="card">
      <div class="label">X Diff (X1 - X2)</div>
      <div class="value" id="vXDiff" style="color:#3b82f6">-</div>
    </div>
    <div class="card">
      <div class="label">Y Diff (Y2 - Y1)</div>
      <div class="value" id="vYDiff" style="color:#eab308">-</div>
    </div>
    <div class="card">
      <div class="label">Z Raw</div>
      <div class="value" id="vZRaw" style="color:#f97316">-</div>
    </div>
  </div>

  <div class="bar-section">
    <h2>Force Bars <span id="barCenter" style="font-weight:normal;font-size:0.75rem">center = <span id="cVal">2048</span></span></h2>
    <div class="bars-row" style="display:flex; gap:24px; justify-content:center; align-items:flex-end;">
      <div class="bar-unit">
        <div class="bar-label">X (X1 − X2)</div>
        <div class="bar-container bar-x">
          <div class="center-line"></div>
          <div class="bar-fill" id="fillX"></div>
        </div>
        <div class="bar-val" id="valX">0</div>
      </div>
      <div class="bar-unit">
        <div class="bar-label">Y (Y2 − Y1)</div>
        <div class="bar-container bar-y">
          <div class="center-line"></div>
          <div class="bar-fill" id="fillY"></div>
        </div>
        <div class="bar-val" id="valY">0</div>
      </div>
      <div class="bar-unit">
        <div class="bar-label">Z (force)</div>
        <div class="bar-container bar-z">
          <div class="center-line"></div>
          <div class="bar-fill" id="fillZ"></div>
        </div>
        <div class="bar-val" id="valZ">0</div>
      </div>
    </div>
  </div>

  <div class="controls">
    <div class="ctrl-row">
      <button id="btnRemove" onclick="removeOffsets()">Remove Offsets</button>
      <button id="btnClear" class="secondary" onclick="clearOffsets()">Clear Offsets</button>
      <button class="danger" onclick="location.reload()">Reconnect</button>
    </div>
    <div class="ctrl-row">
      <div class="throttle">
        <label>Poll interval: <span id="pollLbl">150 ms</span></label>
        <input type="range" id="pollRange" min="50" max="1000" step="50" value="150">
      </div>
    </div>
  </div>

<script>
const API = "/api/sensors";
let pollMs = 150;
let timer = null;

const els = {
  vX1: document.getElementById('vX1'), vX2: document.getElementById('vX2'),
  vY1: document.getElementById('vY1'), vY2: document.getElementById('vY2'),
  vZ:  document.getElementById('vZ'),
  rawX1: document.getElementById('rawX1'), rawX2: document.getElementById('rawX2'),
  rawY1: document.getElementById('rawY1'), rawY2: document.getElementById('rawY2'),
  rawZ:  document.getElementById('rawZ'),
  vXDiff: document.getElementById('vXDiff'), vYDiff: document.getElementById('vYDiff'), vZRaw: document.getElementById('vZRaw'),
  fillX: document.getElementById('fillX'), fillY: document.getElementById('fillY'), fillZ: document.getElementById('fillZ'),
  valX: document.getElementById('valX'), valY: document.getElementById('valY'), valZ: document.getElementById('valZ'),
  cVal: document.getElementById('cVal'), status: document.getElementById('status'), dot: document.getElementById('dot'),
  pollRange: document.getElementById('pollRange'), pollLbl: document.getElementById('pollLbl'),
  btnRemove: document.getElementById('btnRemove')
};

function setConnected(ok) {
  els.dot.style.background = ok ? '#22c55e' : '#ef4444';
  els.dot.style.boxShadow = ok ? '0 0 8px #22c55e' : '0 0 8px #ef4444';
  els.status.textContent = ok ? 'Connected to ESP32 (192.168.4.1)' : 'Lost connection to ESP32 - retrying...';
  els.status.style.color = ok ? '#22c55e' : '#ef4444';
}

function updateBar(fillEl, valEl, value, center) {
  const dev = value - center;
  const maxDev = 1024;
  const container = fillEl.parentElement;
  const maxHeight = 120;
  let h = Math.abs(dev) / maxDev * maxHeight;
  h = Math.min(h, maxHeight);
  valEl.textContent = dev.toFixed(0);
  fillEl.style.height = h + 'px';
  if (dev >= 0) {
    fillEl.style.bottom = '50%';
    fillEl.style.top = 'auto';
  } else {
    fillEl.style.top = '50%';
    fillEl.style.bottom = 'auto';
  }
}

async function fetchSensors() {
  try {
    const res = await fetch(API, { cache: 'no-store' });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const d = await res.json();
    setConnected(true);

    els.vX1.textContent = d.x1;
    els.vX2.textContent = d.x2;
    els.vY1.textContent = d.y1;
    els.vY2.textContent = d.y2;
    els.vZ.textContent = d.z;
    els.rawX1.textContent = 'raw: ' + d.rawX1;
    els.rawX2.textContent = 'raw: ' + d.rawX2;
    els.rawY1.textContent = 'raw: ' + d.rawY1;
    els.rawY2.textContent = 'raw: ' + d.rawY2;
    els.rawZ.textContent = 'raw: ' + d.rawZ;

    els.vXDiff.textContent = d.xDiff;
    els.vYDiff.textContent = d.yDiff;
    els.vZRaw.textContent = d.zRaw;

    els.cVal.textContent = d.adcCenter;
    const center = d.adcCenter;
    const zDev = d.offsetsActive ? d.z : d.z - center;
    updateBar(els.fillX, els.valX, d.xDiff, 0);
    updateBar(els.fillY, els.valY, d.yDiff, 0);
    updateBar(els.fillZ, els.valZ, zDev, 0);

    if (d.offsetsActive) els.btnRemove.textContent = 'Offsets Active';
    else els.btnRemove.textContent = 'Remove Offsets';
  } catch (e) {
    setConnected(false);
  }
}

function startPoll() {
  if (timer) clearInterval(timer);
  timer = setInterval(fetchSensors, pollMs);
  fetchSensors();
}

function removeOffsets() {
  fetch('/remove_offsets', { cache: 'no-store' }).then(() => startPoll());
}
function clearOffsets() {
  fetch('/clear_offsets', { cache: 'no-store' }).then(() => startPoll());
}

els.pollRange.addEventListener('input', (e) => {
  pollMs = parseInt(e.target.value, 10);
  els.pollLbl.textContent = pollMs + ' ms';
  startPoll();
});

// kick off
startPoll();
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send(200, "text/html", HTML_PAGE);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  analogReadResolution(12);          // 0 - 4095
  analogSetAttenuation(ADC_11db);    // approx 0 - 3.3 V range

  // Prime filters with a few reads so the first values aren't zero
  for (int i = 0; i < FILTER_SIZE; i++) {
    filtX1.add(readAdc(PIN_X1));
    filtX2.add(readAdc(PIN_X2));
    filtY1.add(readAdc(PIN_Y1));
    filtY2.add(readAdc(PIN_Y2));
    filtZ .add(readAdc(PIN_Z));
    delay(10);
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  delay(100);

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/api/sensors", handleApi);
  server.on("/remove_offsets", handleRemoveOffsets);
  server.on("/clear_offsets", handleClearOffsets);
  server.begin();

  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
