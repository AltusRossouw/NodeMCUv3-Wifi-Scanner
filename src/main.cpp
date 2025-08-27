#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* AP_SSID     = "WiFiScanner-ESP8266";
const char* AP_PASSWORD = "scan12345"; // minimum 8 chars

ESP8266WebServer server(80);

// Simple HTML UI
const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8" />
<meta name="viewport" content="width=device-width, initial-scale=1" />
<title>ESP8266 Wi-Fi Scanner</title>
<style>
  body { font-family: system-ui, -apple-system, Segoe UI, Roboto, sans-serif; margin: 1rem; color: #222; }
  h1 { font-size: 1.25rem; }
  button { padding: .5rem .9rem; border: 1px solid #888; border-radius: 6px; background: #f4f4f4; cursor: pointer; }
  button:disabled { opacity: 0.6; cursor: not-allowed; }
  #status { margin: .75rem 0; font-size: .95rem; }
  table { border-collapse: collapse; width: 100%; max-width: 900px; }
  th, td { border: 1px solid #ddd; padding: .5rem; font-size: .95rem; }
  th { background: #fafafa; text-align: left; }
  .mono { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; }
</style>
</head>
<body>
  <h1>ESP8266 Wi‑Fi Scanner</h1>
  <p>Click scan to list nearby networks. This can take a few seconds.</p>
  <button id="scanBtn" onclick="doScan()">Scan</button>
  <div id="status"></div>
  <div id="results"></div>

<script>
async function doScan() {
  const btn = document.getElementById('scanBtn');
  const status = document.getElementById('status');
  const results = document.getElementById('results');
  btn.disabled = true;
  status.textContent = "Scanning...";
  results.innerHTML = "";
  try {
    const resp = await fetch('/scan', { cache: 'no-store' });
    if (!resp.ok) throw new Error('HTTP ' + resp.status);
    const data = await resp.json();
    status.textContent = "Found " + data.count + " network(s).";
    if (!Array.isArray(data.networks) || data.networks.length === 0) {
      results.innerHTML = "<p>No networks found.</p>";
      return;
    }
    const rows = data.networks.map(n => `
      <tr>
        <td class="mono">${escapeHtml(n.ssid)}</td>
        <td>${n.rssi} dBm</td>
        <td>${n.channel}</td>
        <td>${n.encryption}</td>
        <td>${n.hidden ? "yes" : "no"}</td>
        <td>${n.bssid || ""}</td>
      </tr>
    `).join("");
    results.innerHTML = `
      <table>
        <thead>
          <tr>
            <th>SSID</th>
            <th>RSSI</th>
            <th>Channel</th>
            <th>Security</th>
            <th>Hidden</th>
            <th>BSSID</th>
          </tr>
        </thead>
        <tbody>${rows}</tbody>
      </table>
    `;
  } catch (e) {
    status.textContent = "Scan failed: " + e.message;
  } finally {
    btn.disabled = false;
  }
}
function escapeHtml(s) {
  return String(s).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}
</script>
</body>
</html>
)HTML";

static String jsonEscape(const String& in) {
  String out; out.reserve(in.length() + 4);
  for (size_t i = 0; i < in.length(); ++i) {
    char c = in[i];
    switch (c) {
      case '\\': out += "\\\\"; break;
      case '"':  out += "\\\""; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if ((unsigned char)c < 0x20) {
          char buf[7];
          snprintf(buf, sizeof(buf), "\\u%04x", c);
          out += buf;
        } else {
          out += c;
        }
    }
  }
  return out;
}

static String encTypeToString(uint8_t t) {
  // ESP8266 Arduino core enc types
  switch (t) {
    case ENC_TYPE_NONE: return "OPEN";
    case ENC_TYPE_WEP: return "WEP";
    case ENC_TYPE_TKIP: return "WPA-PSK (TKIP)";
    case ENC_TYPE_CCMP: return "WPA2-PSK (CCMP)";
    case ENC_TYPE_AUTO: return "WPA/WPA2-PSK";
    default: return String("ENC(") + t + ")";
  }
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", FPSTR(INDEX_HTML));
}

void handleScan() {
  // Blocking scan (simple and reliable)
  int n = WiFi.scanNetworks(/*async=*/false, /*hidden=*/true);
  String json = "{\"count\":" + String(n) + ",\"networks\":[";
  for (int i = 0; i < n; i++) {
    if (i) json += ",";
    String ssid = WiFi.SSID(i);
    String bssid = WiFi.BSSIDstr(i); // MAC of AP
    int32 rssi = WiFi.RSSI(i);
    uint8_t enc = WiFi.encryptionType(i);
    int32 channel = WiFi.channel(i);
    bool hidden = WiFi.isHidden(i);

    json += "{";
    json += "\"ssid\":\"" + jsonEscape(ssid) + "\",";
    json += "\"bssid\":\"" + jsonEscape(bssid) + "\",";
    json += "\"rssi\":" + String(rssi) + ",";
    json += "\"channel\":" + String(channel) + ",";
    json += "\"encryption\":\"" + encTypeToString(enc) + "\",";
    json += "\"hidden\":" + String(hidden ? "true" : "false");
    json += "}";
  }
  json += "]}";

  // Cleanup scan results from RAM
  WiFi.scanDelete();

  server.send(200, "application/json; charset=utf-8", json);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // Start in AP+STA so we can scan while serving UI
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);

  bool apOk = WiFi.softAP(AP_SSID, AP_PASSWORD);
  IPAddress ip = WiFi.softAPIP();

  Serial.println();
  Serial.println("ESP8266 Wi-Fi Scanner");
  Serial.printf("AP start: %s\n", apOk ? "OK" : "FAILED");
  Serial.printf("SSID: %s  PASS: %s\n", AP_SSID, AP_PASSWORD);
  Serial.printf("Open http://%s/ (default 192.168.4.1)\n", ip.toString().c_str());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/scan", HTTP_GET, handleScan);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}