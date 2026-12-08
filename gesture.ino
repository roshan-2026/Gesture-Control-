#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <U8g2lib.h>
#include <SparkFun_APDS9960.h>

// ===================== PIN DEFINITIONS =====================
constexpr uint8_t I2C_SDA   = 21;
constexpr uint8_t I2C_SCL   = 22;
constexpr uint8_t LIGHT_PIN = 26;  // 220 Ohm -> Red LED
constexpr uint8_t FAN_PIN   = 27;  // 1 kOhm  -> 2N2222A Base

// ===================== WI-FI AP CONFIG =====================
const char* AP_SSID = "ESP32FK";
const char* AP_PASS = "ECE2026FK";

// ===================== HARDWARE OBJECTS ====================
// Full-buffer hardware I2C constructor explicitly for 1.3" SH1106 (128x64)
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
SparkFun_APDS9960 apds = SparkFun_APDS9960();
WebServer server(80);

// ===================== SYSTEM STATE ========================
bool lightState = false;
bool fanState   = false;
bool apdsReady  = false;
String apIP     = "192.168.4.1";

// ===================== CUSTOM 24x24 XBM ICONS ==============
// XBM format (LSB = leftmost pixel) for u8g2.drawXBMP()

// Light OFF (Outline Bulb)
static const unsigned char light_off_icon[] U8X8_PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3C, 0x00,
  0x00, 0xC3, 0x00, 0x80, 0x00, 0x01, 0x40, 0x00, 0x02,
  0x40, 0x00, 0x02, 0x40, 0x00, 0x02, 0x40, 0x00, 0x02,
  0x40, 0x00, 0x02, 0x80, 0x00, 0x01, 0x80, 0x00, 0x01,
  0x00, 0x81, 0x00, 0x00, 0x42, 0x00, 0x00, 0x42, 0x00,
  0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x3C, 0x00,
  0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Light ON (Lit Bulb with Rays)
static const unsigned char light_on_icon[] U8X8_PROGMEM = {
  0x00, 0x18, 0x00, 0x10, 0x18, 0x08, 0x20, 0x3C, 0x04,
  0x00, 0xFF, 0x00, 0x80, 0xFF, 0x01, 0xC0, 0xFF, 0x03,
  0xC0, 0xFF, 0x03, 0xC6, 0xFF, 0x63, 0xC0, 0xFF, 0x03,
  0xC0, 0xFF, 0x03, 0x80, 0xFF, 0x01, 0x90, 0xFF, 0x09,
  0x08, 0xFF, 0x10, 0x00, 0x7E, 0x00, 0x00, 0x7E, 0x00,
  0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x3C, 0x00,
  0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Fan OFF (Outline Blades)
static const unsigned char fan_off_icon[] U8X8_PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x42, 0x00,
  0x00, 0x42, 0x00, 0x00, 0x42, 0x00, 0x00, 0x42, 0x00,
  0x00, 0x24, 0x00, 0x00, 0x18, 0x00, 0x00, 0x18, 0x00,
  0x3C, 0x3C, 0x3C, 0x42, 0x42, 0x42, 0x82, 0x81, 0x41,
  0x82, 0x81, 0x41, 0x42, 0x42, 0x42, 0x3C, 0x3C, 0x3C,
  0x00, 0x18, 0x00, 0x00, 0x18, 0x00, 0x00, 0x24, 0x00,
  0x00, 0x42, 0x00, 0x00, 0x42, 0x00, 0x00, 0x42, 0x00,
  0x00, 0x42, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x00
};

// Fan ON (Solid Blades)
static const unsigned char fan_on_icon[] U8X8_PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x7E, 0x00,
  0x00, 0x7E, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x7E, 0x00,
  0x00, 0x3C, 0x00, 0x00, 0x18, 0x00, 0x00, 0x18, 0x00,
  0x3C, 0x3C, 0x3C, 0x7E, 0x66, 0x7E, 0xFE, 0xC3, 0x7F,
  0xFE, 0xC3, 0x7F, 0x7E, 0x66, 0x7E, 0x3C, 0x3C, 0x3C,
  0x00, 0x18, 0x00, 0x00, 0x18, 0x00, 0x00, 0x3C, 0x00,
  0x00, 0x7E, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x7E, 0x00,
  0x00, 0x7E, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x00
};

// ===================== EMBEDDED WEB APP ====================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Smart Room Controller</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: system-ui, -apple-system, sans-serif; }
    body { background: #0f172a; color: #f8fafc; min-height: 100vh; display: flex; justify-content: center; align-items: center; padding: 16px; }
    .container { width: 100%; max-width: 420px; }
    header { text-align: center; margin-bottom: 20px; }
    header h1 { font-size: 1.4rem; font-weight: 700; color: #38bdf8; }
    header p { font-size: 0.85rem; color: #94a3b8; margin-top: 4px; }
    .card { background: #1e293b; border: 1px solid #334155; border-radius: 16px; padding: 18px; margin-bottom: 14px; }
    .card-top { display: flex; justify-content: space-between; align-items: center; margin-bottom: 14px; }
    .title { font-size: 1.1rem; font-weight: 600; }
    .badge { padding: 4px 12px; border-radius: 999px; font-size: 0.8rem; font-weight: 700; letter-spacing: 0.5px; }
    .badge.on  { background: #22c55e; color: #052e16; }
    .badge.off { background: #334155; color: #cbd5e1; }
    .btn-row { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
    button { border: none; border-radius: 10px; padding: 12px; font-size: 0.95rem; font-weight: 600; cursor: pointer; transition: transform 0.08s, opacity 0.15s; }
    button:active { transform: scale(0.97); }
    .btn-on  { background: #0ea5e9; color: #ffffff; }
    .btn-off { background: #475569; color: #f8fafc; }
    .gestures { font-size: 0.82rem; color: #94a3b8; line-height: 1.6; }
    .gestures strong { color: #e2e8f0; }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <h1>Smart Room Controller</h1>
      <p>ESP32 AP &bull; Gesture &amp; Wi-Fi Sync</p>
    </header>

    <div class="card">
      <div class="card-top">
        <span class="title">Light (Red LED)</span>
        <span id="lightBadge" class="badge off">OFF</span>
      </div>
      <div class="btn-row">
        <button class="btn-on" onclick="setDevice('light', 1)">Turn ON</button>
        <button class="btn-off" onclick="setDevice('light', 0)">Turn OFF</button>
      </div>
    </div>

    <div class="card">
      <div class="card-top">
        <span class="title">Fan (DC Motor)</span>
        <span id="fanBadge" class="badge off">OFF</span>
      </div>
      <div class="btn-row">
        <button class="btn-on" onclick="setDevice('fan', 1)">Turn ON</button>
        <button class="btn-off" onclick="setDevice('fan', 0)">Turn OFF</button>
      </div>
    </div>

    <div class="card gestures">
      <strong>Touchless Gestures (APDS-9960):</strong><br>
      Swipe <strong>RIGHT</strong>: Light ON &nbsp;|&nbsp; Swipe <strong>LEFT</strong>: Light OFF<br>
      Swipe <strong>UP</strong>: Fan ON &nbsp;|&nbsp; Swipe <strong>DOWN</strong>: Fan OFF
    </div>
  </div>

  <script>
    function renderUI(data) {
      const lb = document.getElementById('lightBadge');
      const fb = document.getElementById('fanBadge');
      lb.textContent = data.light ? 'ON' : 'OFF';
      lb.className = 'badge ' + (data.light ? 'on' : 'off');
      fb.textContent = data.fan ? 'ON' : 'OFF';
      fb.className = 'badge ' + (data.fan ? 'on' : 'off');
    }

    async function fetchStatus() {
      try {
        const res = await fetch('/status');
        if (res.ok) renderUI(await res.json());
      } catch (e) {}
    }

    async function setDevice(device, state) {
      try {
        const res = await fetch(`/set?device=${device}&state=${state}`);
        if (res.ok) renderUI(await res.json());
      } catch (e) {}
    }

    fetchStatus();
    setInterval(fetchStatus, 1000); // Sync gesture changes to web app
  </script>
</body>
</html>
)rawliteral";

// ===================== OLED RENDERING ======================
void updateOLED() {
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  u8g2.setFont(u8g2_font_6x10_tf);

  // Header: Wi-Fi AP IP Address
  String header = "AP: " + apIP;
  u8g2.drawStr(16, 10, header.c_str());
  u8g2.drawHLine(0, 13, 128);
  u8g2.drawVLine(64, 14, 50);

  // ---- Left Column: LIGHT ----
  u8g2.drawStr(17, 24, "LIGHT");
  u8g2.drawXBMP(20, 26, 24, 24, lightState ? light_on_icon : light_off_icon);
  if (lightState) {
    u8g2.drawRBox(14, 52, 36, 11, 2);
    u8g2.setDrawColor(0);
    u8g2.drawStr(26, 61, "ON");
    u8g2.setDrawColor(1);
  } else {
    u8g2.drawRFrame(14, 52, 36, 11, 2);
    u8g2.drawStr(23, 61, "OFF");
  }

  // ---- Right Column: FAN ----
  u8g2.drawStr(87, 24, "FAN");
  u8g2.drawXBMP(84, 26, 24, 24, fanState ? fan_on_icon : fan_off_icon);
  if (fanState) {
    u8g2.drawRBox(78, 52, 36, 11, 2);
    u8g2.setDrawColor(0);
    u8g2.drawStr(90, 61, "ON");
    u8g2.setDrawColor(1);
  } else {
    u8g2.drawRFrame(78, 52, 36, 11, 2);
    u8g2.drawStr(87, 61, "OFF");
  }

  u8g2.sendBuffer();
}

// ===================== HARDWARE CONTROL ====================
void applyOutputsAndRefresh() {
  digitalWrite(LIGHT_PIN, lightState ? HIGH : LOW);
  digitalWrite(FAN_PIN,   fanState   ? HIGH : LOW);
  updateOLED();
}

String buildStatusJSON() {
  String json = "{\"light\":";
  json += lightState ? "true" : "false";
  json += ",\"fan\":";
  json += fanState ? "true" : "false";
  json += "}";
  return json;
}

// ===================== WEB SERVER ROUTES ===================
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  server.send(200, "application/json", buildStatusJSON());
}

void handleSet() {
  if (server.hasArg("device") && server.hasArg("state")) {
    String device = server.arg("device");
    bool newState = (server.arg("state") == "1" || server.arg("state") == "on");

    if (device == "light" && lightState != newState) {
      lightState = newState;
      Serial.printf("[Wi-Fi] Light -> %s\n", lightState ? "ON" : "OFF");
      applyOutputsAndRefresh();
    } else if (device == "fan" && fanState != newState) {
      fanState = newState;
      Serial.printf("[Wi-Fi] Fan -> %s\n", fanState ? "ON" : "OFF");
      applyOutputsAndRefresh();
    }
  }
  server.send(200, "application/json", buildStatusJSON());
}

// ===================== GESTURE HANDLER =====================
void handleGesture() {
  if (!apdsReady || !apds.isGestureAvailable()) {
    return;
  }

  int gesture = apds.readGesture();
  bool stateChanged = false;

  switch (gesture) {
    case DIR_RIGHT:
      Serial.println("[Gesture] RIGHT -> Light ON");
      if (!lightState) { lightState = true; stateChanged = true; }
      break;

    case DIR_LEFT:
      Serial.println("[Gesture] LEFT -> Light OFF");
      if (lightState) { lightState = false; stateChanged = true; }
      break;

    case DIR_UP:
      Serial.println("[Gesture] UP -> Fan ON");
      if (!fanState) { fanState = true; stateChanged = true; }
      break;

    case DIR_DOWN:
      Serial.println("[Gesture] DOWN -> Fan OFF");
      if (fanState) { fanState = false; stateChanged = true; }
      break;

    case DIR_NEAR:
      Serial.println("[Gesture] NEAR (Ignored)");
      break;

    case DIR_FAR:
      Serial.println("[Gesture] FAR (Ignored)");
      break;

    default:
      Serial.println("[Gesture] NONE");
      break;
  }

  if (stateChanged) {
    applyOutputsAndRefresh();
  }
}

// ===================== SETUP & LOOP ========================
void setup() {
  Serial.begin(115200);
  delay(200);

  // Initialize outputs LOW immediately to prevent motor/LED glitches on boot
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(LIGHT_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);

  // Initialize shared I2C bus (100 kHz for stable breadboard signal integrity)
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  // Initialize SH1106 OLED Display
  u8g2.begin();

  // Initialize APDS-9960 in polling mode (interrupts = false)
  if (apds.init()) {
    if (apds.enableGestureSensor(false)) {
      apdsReady = true;
      Serial.println("APDS-9960 initialized and gesture engine enabled.");
    } else {
      Serial.println("ERROR: APDS-9960 gesture engine failed to start.");
    }
  } else {
    Serial.println("ERROR: APDS-9960 init failed. Check 3.3V and SDA/SCL wiring.");
  }

  // Start ESP32 Wi-Fi Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  apIP = WiFi.softAPIP().toString();
  Serial.print("Wi-Fi AP Started | SSID: ");
  Serial.print(AP_SSID);
  Serial.print(" | IP: ");
  Serial.println(apIP);

  // Configure HTTP Routes
  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.on("/set", handleSet);
  server.begin();
  Serial.println("HTTP Web Server started.");

  // Initial OLED render
  applyOutputsAndRefresh();
}

void loop() {
  server.handleClient();
  handleGesture();
}
