#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>

// ----------------------
// CONFIG
// ----------------------
// Choose one mode: AP (hotspot) or STA (join your Wi-Fi)
#define WIFI_MODE_AP   0       // set to 0 to use Station mode
const char* AP_SSID = "ESP-ARM";
const char* AP_PASS = "changeme123";

const char* STA_SSID = "*****";
const char* STA_PASS = "******";

// WebSocket port must match the website (default 81)
const uint16_t WS_PORT = 81;

// Serial baud must match your Arduino side
const long UART_BAUD = 115200;

// Optional: protect against flooding
const size_t MAX_FRAME_LEN = 64;     // max chars per incoming WS message

WebSocketsServer ws(WS_PORT);

void wsEvent(uint8_t clientId, WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED: {
      IPAddress ip = ws.remoteIP(clientId);
      // Notify client
      ws.sendTXT(clientId, "WS: connected");
      break;
    }
    case WStype_TEXT: {
      // Forward text frames to UART (newline handled by the webpage already,
      // but if not present, we add one).
      if (length > MAX_FRAME_LEN) return; // ignore huge frames
      bool endsNl = (length && (payload[length-1] == '\n' || payload[length-1] == '\r'));
      Serial.write(payload, length);
      if (!endsNl) Serial.write('\n');
      break;
    }
    case WStype_BIN: {
      // (optional) Forward binary raw to UART
      Serial.write(payload, length);
      break;
    }
    case WStype_DISCONNECTED:
    default:
      break;
  }
}

void setupWifiAndReportIP() {
  Serial.println("\n[WiFi] Starting…");
#if WIFI_MODE_AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress ap = WiFi.softAPIP();
  Serial.print("[WiFi] AP mode. SSID="); Serial.print(AP_SSID);
  Serial.print("  IP="); Serial.println(ap);          // typically 192.168.4.1
#else
  WiFi.mode(WIFI_STA);
  WiFi.begin(STA_SSID, STA_PASS);
  Serial.print("[WiFi] STA mode. Connecting to "); Serial.println(STA_SSID);

  // Wait up to 20s for connection
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WiFi] Connected. IP="); Serial.println(WiFi.localIP());
  } else {
    Serial.println("[WiFi] Failed to connect. Falling back to AP mode.");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("[WiFi] AP SSID="); Serial.print(AP_SSID);
    Serial.print("  IP="); Serial.println(WiFi.softAPIP());
  }
#endif
}


void setup() {
  // IMPORTANT: GPIO1=TX0, GPIO3=RX0 are shared with USB serial.
  // Disconnect external device while flashing, then reconnect.
  Serial.begin(UART_BAUD);
  delay(50);
  setupWifiAndReportIP();
  ws.begin();
  ws.onEvent(wsEvent);

  // Optional: reduce Nagle/latency for snappier control
  // (no explicit call needed with arduinoWebSockets; it already does short writes)
}

void loop() {
  ws.loop();

  // Read anything coming from Arduino UART and broadcast to all WS clients
  static char buf[96];
  size_t n = 0;

  // Collect available bytes quickly
  while (Serial.available() && n < sizeof(buf)) {
    buf[n++] = (char)Serial.read();
    // Optionally split on newline and flush early
  }
  if (n) {
    ws.broadcastTXT((uint8_t*)buf, n);
  }
}
