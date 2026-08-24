#include "WebDashboard.h"
#include <ESPmDNS.h>
#include "RobotConfig.h"
#include "WebDashboardAssets.h"

namespace {
  String jsonFloat(float value, int decimals) {
    if (isnan(value)) {
      return "null";
    }
    return String(value, decimals);
  }

  const char* jsonBool(bool value) {
    return value ? "true" : "false";
  }

  String jsonEscape(const String& value) {
    String escaped;
    escaped.reserve(value.length() + 4);
    for (unsigned int i = 0; i < value.length(); i++) {
      char c = value.charAt(i);
      if (c == '"' || c == '\\') {
        escaped += '\\';
      }
      escaped += c;
    }
    return escaped;
  }

  bool hasText(const char* value) {
    return value != nullptr && value[0] != '\0';
  }
}

WebDashboard::WebDashboard()
  : _server(80),
    _initialized(false),
    _preferences(),
    _staState(StaState::NotConfigured),
    _staConfigured(false),
    _staConnectStarted(false),
    _scanStarted(false),
    _lastStaConnected(false),
    _mdnsStarted(false),
    _staSsid(""),
    _staPassword(""),
    _lastStaAttemptMs(0),
    _alarmEnabled(true),
    _alarmMuted(false),
    _alarmTestRequested(false),
    _modeCommandCounter(0),
    _lastCommandReceivedMs(0),
    _lastCommandSequence(0),
    _lastWiFiUpdateMs(0),
    _lastWiFiTelemetryMs(0),
    _pendingManualSensorHeadCommand(ManualSensorHeadCommand::None) {}

void WebDashboard::begin(const char* ssid, const char* password, const char* staSsid, const char* staPassword) {
  loadSavedStaCredentials(staSsid, staPassword);

  WiFi.mode(_staConfigured ? WIFI_AP_STA : WIFI_AP);
  // Motors dominate the robot power budget; disabling modem sleep favors
  // predictable dashboard command latency over small ESP32 energy savings.
  WiFi.setSleep(false);
  WiFi.softAP(ssid, password);
  delay(100);
  refreshWiFiTelemetry(true);

  if (_staConfigured) {
    _staState = StaState::Connecting;
    beginStaAssociation();
    _staConnectStarted = true;
    _lastStaAttemptMs = millis();
  }

  _server.on("/", [this]() { handleRoot(); });
  _server.on("/dashboard.css", [this]() { handleCss(); });
  _server.on("/dashboard.js", [this]() { handleJs(); });
  _server.on("/data", [this]() { handleData(); });
  _server.on("/mode", [this]() { handleMode(); });
  _server.on("/turn-mode", [this]() { handleTurnMode(); });
  _server.on("/cmd", [this]() { handleCommand(); });
  _server.on("/sensor-head", [this]() { handleSensorHead(); });
  _server.on("/alarm/enable", [this]() { handleAlarmEnable(); });
  _server.on("/alarm/mute", [this]() { handleAlarmMute(); });
  _server.on("/alarm/test", [this]() { handleAlarmTest(); });
  _server.on("/wifi/scan", [this]() { handleWifiScan(); });
  _server.on("/wifi/connect", HTTP_POST, [this]() { handleWifiConnect(); });
  _server.on("/wifi/forget", HTTP_POST, [this]() { handleWifiForget(); });
  _server.on("/mode/auto", [this]() { handleModeAuto(); });
  _server.on("/mode/manual", [this]() { handleModeManual(); });
  _server.on("/control/forward", [this]() { handleControlForward(); });
  _server.on("/control/backward", [this]() { handleControlBackward(); });
  _server.on("/control/left", [this]() { handleControlLeft(); });
  _server.on("/control/right", [this]() { handleControlRight(); });
  _server.on("/control/stop", [this]() { handleControlStop(); });
  _server.begin();
  _initialized = true;

  Serial.println("[WebDashboard] Access Point started");
  Serial.print("[WebDashboard] SSID: ");
  Serial.println(ssid);
  Serial.print("[WebDashboard] AP IP: ");
  Serial.println(WiFi.softAPIP());
  if (_staConfigured) {
    Serial.println("[WebDashboard] STA connection configured.");
  }
}

void WebDashboard::loop() {
  if (_initialized) {
    _server.handleClient();
  }
  updateWiFi();
}

void WebDashboard::setData(const DashboardData& data) {
  _data = data;
  refreshWiFiTelemetry();
}

void WebDashboard::setNavigationDecision(const String& decision) {
  _data.navigationDecision = decision;
}

void WebDashboard::setControlMode(const String& mode) {
  _data.controlMode = mode;
}

void WebDashboard::setTurnMode(const String& mode) {
  _data.turnMode = mode;
}

void WebDashboard::setPendingCommand(const String& command) {
  _pendingCommand = command;
}

const String& WebDashboard::getControlMode() const {
  return _data.controlMode;
}

const String& WebDashboard::getTurnMode() const {
  return _data.turnMode;
}

const String& WebDashboard::getPendingCommand() const {
  return _pendingCommand;
}

ManualSensorHeadCommand WebDashboard::consumeManualSensorHeadCommand() {
  ManualSensorHeadCommand command = _pendingManualSensorHeadCommand;
  _pendingManualSensorHeadCommand = ManualSensorHeadCommand::None;
  return command;
}

bool WebDashboard::isAlarmEnabled() const {
  return _alarmEnabled;
}

bool WebDashboard::isAlarmMuted() const {
  return _alarmMuted || !_alarmEnabled;
}

bool WebDashboard::consumeAlarmTestRequest() {
  bool requested = _alarmTestRequested;
  _alarmTestRequested = false;
  return requested;
}

unsigned long WebDashboard::modeCommandCounter() const {
  return _modeCommandCounter;
}

unsigned long WebDashboard::lastCommandReceivedMs() const {
  return _lastCommandReceivedMs;
}

IPAddress WebDashboard::localIP() const {
  return WiFi.softAPIP();
}

void WebDashboard::handleRoot() {
  _server.send_P(200, "text/html", DASHBOARD_HTML);
}

void WebDashboard::handleCss() {
  _server.send_P(200, "text/css", DASHBOARD_CSS);
}

void WebDashboard::handleJs() {
  _server.send_P(200, "application/javascript", DASHBOARD_JS);
}

void WebDashboard::handleData() {
  _server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  _server.sendHeader("Pragma", "no-cache");
  _server.sendHeader("Expires", "0");
  refreshWiFiTelemetry();
  sendJson();
}

void WebDashboard::handleMode() {
  if (!_server.hasArg("set")) {
    _server.send(400, "text/plain", "ERR");
    return;
  }

  String mode = _server.arg("set");
  mode.toUpperCase();
  if (mode != "AUTO" && mode != "MANUAL") {
    _server.send(400, "text/plain", "ERR");
    return;
  }

  applyMode(mode);
  sendOk();
}

void WebDashboard::handleTurnMode() {
  if (!_server.hasArg("set")) {
    _server.send(400, "text/plain", "ERR");
    return;
  }

  String mode = _server.arg("set");
  mode.toUpperCase();
  if (mode != "PIVOT" && mode != "SPIN") {
    _server.send(400, "text/plain", "ERR");
    return;
  }

  applyTurnMode(mode);
  sendOk();
}

void WebDashboard::handleCommand() {
  if (!_server.hasArg("move")) {
    _server.send(400, "text/plain", "ERR");
    return;
  }

  String command = _server.arg("move");
  command.toUpperCase();
  if (command != "FORWARD" && command != "BACKWARD" && command != "LEFT" &&
      command != "RIGHT" && command != "STOP") {
    _server.send(400, "text/plain", "ERR");
    return;
  }

  bool sequenced = _server.hasArg("seq");
  unsigned long sequence = 0;
  if (sequenced) {
    String sequenceText = _server.arg("seq");
    if (sequenceText.length() == 0) {
      _server.send(400, "text/plain", "ERR");
      return;
    }
    for (unsigned int i = 0; i < sequenceText.length(); i++) {
      if (!isDigit(sequenceText.charAt(i))) {
        _server.send(400, "text/plain", "ERR");
        return;
      }
    }
    sequence = strtoul(sequenceText.c_str(), nullptr, 10);
    if (sequence == 0) {
      _server.send(400, "text/plain", "ERR");
      return;
    }
  }

  applyCommand(command, sequence, sequenced);
  sendOk();
}

void WebDashboard::handleSensorHead() {
  if (!_server.hasArg("set")) {
    _server.send(400, "text/plain", "Missing set value. Use LEFT, FRONT, or RIGHT.");
    return;
  }

  String orientation = _server.arg("set");
  ManualSensorHeadCommand command = ManualSensorHeadCommand::None;
  if (orientation == "LEFT") {
    command = ManualSensorHeadCommand::Left;
  } else if (orientation == "FRONT") {
    command = ManualSensorHeadCommand::Front;
  } else if (orientation == "RIGHT") {
    command = ManualSensorHeadCommand::Right;
  } else {
    _server.send(400, "text/plain", "Invalid set value. Use LEFT, FRONT, or RIGHT.");
    return;
  }

  if (_data.controlMode != "MANUAL") {
    _server.send(409, "text/plain", "Manual mode required.");
    return;
  }

  // One pending slot prevents overlapping operations; the latest valid request wins.
  _pendingManualSensorHeadCommand = command;
  _server.send(202, "text/plain", "ACCEPTED");
}

void WebDashboard::handleAlarmEnable() {
  _alarmEnabled = true;
  _alarmMuted = false;
  sendOk();
}

void WebDashboard::handleAlarmMute() {
  _alarmEnabled = false;
  _alarmMuted = true;
  sendOk();
}

void WebDashboard::handleAlarmTest() {
  _alarmTestRequested = true;
  sendOk();
}

void WebDashboard::handleWifiScan() {
  sendWifiScanJson();
}

void WebDashboard::handleWifiConnect() {
  if (!_server.hasArg("ssid")) {
    _server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing_ssid\"}");
    return;
  }

  String ssid = _server.arg("ssid");
  String password = _server.hasArg("password") ? _server.arg("password") : "";
  ssid.trim();
  if (ssid.length() == 0) {
    _server.send(400, "application/json", "{\"ok\":false,\"error\":\"empty_ssid\"}");
    return;
  }

  configureSta(ssid, password, true);
  _server.send(200, "application/json", "{\"ok\":true}");
}

void WebDashboard::handleWifiForget() {
  clearStaCredentials();
  _server.send(200, "application/json", "{\"ok\":true}");
}

void WebDashboard::handleModeAuto() {
  applyMode("AUTO");
  sendOk();
}

void WebDashboard::handleModeManual() {
  applyMode("MANUAL");
  sendOk();
}

void WebDashboard::handleControlForward() {
  applyCommand("FORWARD");
  sendOk();
}

void WebDashboard::handleControlBackward() {
  applyCommand("BACKWARD");
  sendOk();
}

void WebDashboard::handleControlLeft() {
  applyCommand("LEFT");
  sendOk();
}

void WebDashboard::handleControlRight() {
  applyCommand("RIGHT");
  sendOk();
}

void WebDashboard::handleControlStop() {
  applyCommand("STOP");
  sendOk();
}

void WebDashboard::applyMode(const String& mode) {
  _data.controlMode = mode;
  _pendingCommand = "";
  _pendingManualSensorHeadCommand = ManualSensorHeadCommand::None;
  _modeCommandCounter++;
}

void WebDashboard::applyTurnMode(const String& mode) {
  _data.turnMode = mode;
}

void WebDashboard::applyCommand(const String& command, unsigned long sequence, bool sequenced) {
  // STOP is an all-mode operator intervention. Directional commands remain
  // Manual-only and continue through the existing command handler.
  if (command == "STOP" || _data.controlMode == "MANUAL") {
    if (sequenced) {
      // The browser assigns increasing sequence numbers. A STOP that reaches
      // the ESP32 first therefore makes every older in-flight direction stale.
      if (sequence <= _lastCommandSequence) {
        // STOP is fail-safe and remains accepted even from a newly opened
        // dashboard that has not synchronized the current sequence yet.
        if (command != "STOP") {
          return;
        }
      } else {
        _lastCommandSequence = sequence;
      }
    } else {
      _lastCommandSequence++;
      if (_lastCommandSequence == 0) {
        _lastCommandSequence = 1;
      }
    }
    _pendingCommand = command;
    _lastCommandReceivedMs = millis();
  }
}

void WebDashboard::configureSta(const String& ssid, const String& password, bool persist) {
  bool sameSsid = _staConfigured && ssid == _staSsid;
  bool passwordProvided = password.length() > 0;
  String nextPassword = (sameSsid && !passwordProvided) ? _staPassword : password;
  bool associationActive = _staState == StaState::Connecting || WiFi.status() == WL_CONNECTED;

  if (sameSsid && !passwordProvided && associationActive) {
    refreshWiFiTelemetry(true);
    return;
  }

  bool credentialsChanged = !sameSsid || nextPassword != _staPassword;
  _staSsid = ssid;
  _staPassword = nextPassword;
  _staConfigured = _staSsid.length() > 0;

  if (persist) {
    _preferences.begin("piku-wifi", false);
    _preferences.putString("ssid", _staSsid);
    _preferences.putString("password", _staPassword);
    _preferences.end();
  }

  if (WiFi.getMode() != WIFI_AP_STA) {
    WiFi.mode(WIFI_AP_STA);
  }
  if (_staConfigured) {
    if (credentialsChanged || WiFi.status() == WL_CONNECTED) {
      WiFi.disconnect(false, false);
    }
    _staState = StaState::Connecting;
    beginStaAssociation();
    _staConnectStarted = true;
    _lastStaAttemptMs = millis();
  } else {
    _staState = StaState::NotConfigured;
    _staConnectStarted = false;
    _lastStaAttemptMs = 0;
  }
  refreshWiFiTelemetry(true);
}

void WebDashboard::loadSavedStaCredentials(const char* fallbackSsid, const char* fallbackPassword) {
  _preferences.begin("piku-wifi", true);
  String savedSsid = _preferences.getString("ssid", "");
  String savedPassword = _preferences.getString("password", "");
  _preferences.end();

  if (savedSsid.length() > 0) {
    _staSsid = savedSsid;
    _staPassword = savedPassword;
  } else if (hasText(fallbackSsid)) {
    _staSsid = fallbackSsid;
    _staPassword = hasText(fallbackPassword) ? fallbackPassword : "";
  } else {
    _staSsid = "";
    _staPassword = "";
  }
  _staConfigured = _staSsid.length() > 0;
  _data.staConfigured = _staConfigured;
  _data.staSsid = _staConfigured ? _staSsid : "";
}

void WebDashboard::clearStaCredentials() {
  _preferences.begin("piku-wifi", false);
  _preferences.remove("ssid");
  _preferences.remove("password");
  _preferences.end();

  _staSsid = "";
  _staPassword = "";
  _staConfigured = false;
  _staConnectStarted = false;
  _staState = StaState::NotConfigured;
  _lastStaAttemptMs = 0;
  updateMdns(false);
  WiFi.disconnect(false, true);
  WiFi.mode(WIFI_AP);
  refreshWiFiTelemetry(true);
}

void WebDashboard::updateWiFi() {
  unsigned long now = millis();
  if (_lastWiFiUpdateMs != 0 &&
      now - _lastWiFiUpdateMs < RobotConfig::WIFI_STATUS_INTERVAL_MS) {
    return;
  }
  _lastWiFiUpdateMs = now;

  if (!_staConfigured) {
    _staState = StaState::NotConfigured;
    refreshWiFiTelemetry(true);
    return;
  }

  setStaStateFromWiFiStatus();
  if (WiFi.status() == WL_CONNECTED) {
    _staConnectStarted = false;
    updateMdns(true);
    refreshWiFiTelemetry(true);
    return;
  }

  updateMdns(false);

  if (_lastStaAttemptMs == 0 || now - _lastStaAttemptMs >= RobotConfig::WIFI_STA_RETRY_MS) {
    if (WiFi.getMode() != WIFI_AP_STA) {
      WiFi.mode(WIFI_AP_STA);
    }
    _staState = StaState::Connecting;
    beginStaAssociation();
    _staConnectStarted = true;
    _lastStaAttemptMs = now;
  }
  refreshWiFiTelemetry(true);
}

void WebDashboard::refreshWiFiTelemetry(bool force) {
  unsigned long now = millis();
  if (!force && _lastWiFiTelemetryMs != 0 &&
      now - _lastWiFiTelemetryMs < RobotConfig::WIFI_STATUS_INTERVAL_MS) {
    applyCachedWiFiTelemetry();
    return;
  }

  _lastWiFiTelemetryMs = now;
  _wifiTelemetry.softApIp = WiFi.softAPIP().toString();
  _wifiTelemetry.localHostname = "piku.local";
  _wifiTelemetry.mdnsActive = _mdnsStarted && WiFi.status() == WL_CONNECTED;
  _wifiTelemetry.staConfigured = _staConfigured;
  _wifiTelemetry.staSsid = _staConfigured ? _staSsid : "";
  setStaStateFromWiFiStatus();
  _wifiTelemetry.staStatus = staStateName(_staState);
  _wifiTelemetry.staConnected = _staConfigured && WiFi.status() == WL_CONNECTED;
  if (_wifiTelemetry.staConnected) {
    _wifiTelemetry.staIp = WiFi.localIP().toString();
    _wifiTelemetry.staRssi = WiFi.RSSI();
    _wifiTelemetry.staSignalQuality = calculateSignalQuality(_wifiTelemetry.staRssi);
  } else {
    _wifiTelemetry.staIp = "0.0.0.0";
    _wifiTelemetry.staRssi = 0;
    _wifiTelemetry.staSignalQuality = 0;
  }
  applyCachedWiFiTelemetry();
}

void WebDashboard::applyCachedWiFiTelemetry() {
  _data.softApIp = _wifiTelemetry.softApIp;
  _data.localHostname = _wifiTelemetry.localHostname;
  _data.mdnsActive = _wifiTelemetry.mdnsActive;
  _data.staConfigured = _wifiTelemetry.staConfigured;
  _data.staSsid = _wifiTelemetry.staSsid;
  _data.staStatus = _wifiTelemetry.staStatus;
  _data.staConnected = _wifiTelemetry.staConnected;
  _data.staIp = _wifiTelemetry.staIp;
  _data.staRssi = _wifiTelemetry.staRssi;
  _data.staSignalQuality = _wifiTelemetry.staSignalQuality;
}

void WebDashboard::beginStaAssociation() {
  if (_staPassword.length() == 0) {
    WiFi.begin(_staSsid.c_str());
  } else {
    WiFi.begin(_staSsid.c_str(), _staPassword.c_str());
  }
}

void WebDashboard::updateMdns(bool staConnected) {
  if (!staConnected) {
    if (_mdnsStarted || _lastStaConnected) {
      MDNS.end();
    }
    _mdnsStarted = false;
    _lastStaConnected = false;
    return;
  }

  if (_mdnsStarted && _lastStaConnected) {
    return;
  }

  if (_mdnsStarted) {
    MDNS.end();
    _mdnsStarted = false;
  }

  if (MDNS.begin("piku")) {
    MDNS.addService("http", "tcp", 80);
    _mdnsStarted = true;
    Serial.println("[WebDashboard] mDNS started: http://piku.local");
  } else {
    _mdnsStarted = false;
    Serial.println("[WebDashboard] mDNS start failed.");
  }
  _lastStaConnected = true;
}

void WebDashboard::setStaStateFromWiFiStatus() {
  if (!_staConfigured) {
    _staState = StaState::NotConfigured;
    return;
  }
  if (_scanStarted && WiFi.scanComplete() == WIFI_SCAN_RUNNING) {
    _staState = StaState::Scanning;
    return;
  }

  wl_status_t status = WiFi.status();
  switch (status) {
    case WL_CONNECTED:
      _staState = StaState::Connected;
      return;
    case WL_CONNECT_FAILED:
      _staState = StaState::AuthFailed;
      _staConnectStarted = false;
      return;
    case WL_NO_SSID_AVAIL:
      _staState = StaState::NoAp;
      _staConnectStarted = false;
      return;
    case WL_IDLE_STATUS:
      _staState = _staConnectStarted ? StaState::Connecting : StaState::Disconnected;
      return;
    case WL_DISCONNECTED:
    default:
      _staState = _staConnectStarted ? StaState::Connecting : StaState::Disconnected;
      return;
  }
}

const char* WebDashboard::staStateName(StaState state) const {
  switch (state) {
    case StaState::NotConfigured: return "NOT_CONFIGURED";
    case StaState::Connecting: return "CONNECTING";
    case StaState::Connected: return "CONNECTED";
    case StaState::AuthFailed: return "AUTH_FAILED";
    case StaState::NoAp: return "NO_AP";
    case StaState::Disconnected: return "DISCONNECTED";
    case StaState::Scanning: return "SCANNING";
  }
  return "DISCONNECTED";
}

void WebDashboard::sendWifiScanJson() {
  if (WiFi.status() == WL_CONNECTED) {
    if (_scanStarted) {
      WiFi.scanDelete();
      _scanStarted = false;
    }
    refreshWiFiTelemetry(true);
    _server.send(200, "application/json",
                 "{\"running\":false,\"blocked\":true,\"reason\":\"STA_CONNECTED\",\"networks\":[]}");
    return;
  }

  int scanStatus = WiFi.scanComplete();
  if (scanStatus == WIFI_SCAN_FAILED) {
    _staState = StaState::Scanning;
    WiFi.scanNetworks(true, true);
    _scanStarted = true;
    _server.send(200, "application/json", "{\"running\":true,\"networks\":[]}");
    return;
  }
  if (scanStatus == WIFI_SCAN_RUNNING) {
    _server.send(200, "application/json", "{\"running\":true,\"networks\":[]}");
    return;
  }

  if (!_scanStarted && scanStatus < 0) {
    _staState = StaState::Scanning;
    WiFi.scanNetworks(true, true);
    _scanStarted = true;
    _server.send(200, "application/json", "{\"running\":true,\"networks\":[]}");
    return;
  }

  String json;
  json.reserve(512);
  json = "{\"running\":false,\"networks\":[";
  int count = scanStatus > 0 ? scanStatus : 0;
  for (int i = 0; i < count; i++) {
    if (i > 0) {
      json += ",";
    }
    bool openNetwork = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    json += "{\"ssid\":\"" + jsonEscape(WiFi.SSID(i)) + "\"" +
            ",\"rssi\":" + String(WiFi.RSSI(i)) +
            ",\"secure\":" + jsonBool(!openNetwork) +
            ",\"security\":\"" + String(openNetwork ? "OPEN" : "SECURED") + "\"" +
            "}";
  }
  json += "]}";
  WiFi.scanDelete();
  _scanStarted = false;
  setStaStateFromWiFiStatus();
  _server.send(200, "application/json", json);
}

int WebDashboard::calculateSignalQuality(int rssi) const {
  if (rssi <= -100) {
    return 0;
  }
  if (rssi >= -50) {
    return 100;
  }
  return 2 * (rssi + 100);
}

void WebDashboard::sendOk() {
  _server.send(200, "text/plain", "OK");
}

void WebDashboard::sendJson() {
  String json;
  json.reserve(1152);
  json = "{\"mode\":\"" + _data.controlMode + "\"" +
         ",\"turnMode\":\"" + _data.turnMode + "\"" +
         ",\"distance\":" + jsonFloat(_data.frontDistance, 1) +
         ",\"distanceValid\":" + jsonBool(_data.distanceValid) +
         ",\"ultrasonicState\":\"" + _data.ultrasonicState + "\"" +
         ",\"distanceSampleSequence\":" + String(_data.distanceSampleSequence) +
         ",\"servoAngle\":" + String(_data.servoAngle) +
         ",\"scanOrientation\":\"" + _data.scanOrientation + "\"" +
         ",\"manualInspectionObstacle\":" + jsonBool(_data.manualInspectionObstacle) +
         ",\"manualInspectionOrientation\":\"" + _data.manualInspectionOrientation + "\"" +
         ",\"temperature\":" + jsonFloat(_data.temperature, 1) +
         ",\"humidity\":" + jsonFloat(_data.humidity, 1) +
         ",\"gasValue\":" + String(_data.gasValue) +
         ",\"gasFilteredValue\":" + String(_data.gasFilteredValue) +
         ",\"mq2Warmup\":" + jsonBool(_data.mq2Warmup) +
         ",\"gasStatus\":\"" + _data.gasStatus + "\"" +
         ",\"flameDetected\":" + jsonBool(_data.flameDetected) +
         ",\"irObstacleDetected\":" + jsonBool(_data.irObstacleDetected) +
         ",\"nearObstacleHazard\":" + jsonBool(_data.nearObstacleHazard) +
         ",\"nearObstacleSource\":\"" + _data.nearObstacleSource + "\"" +
         ",\"ultrasonicWarning\":" + jsonBool(_data.ultrasonicWarning) +
         ",\"safetyState\":\"" + _data.safetyState + "\"" +
         ",\"alarmReason\":\"" + _data.alarmReason + "\"" +
         ",\"alarmSoundState\":\"" + _data.alarmSoundState + "\"" +
         ",\"buzzerState\":\"" + _data.buzzerState + "\"" +
         ",\"motorState\":\"" + _data.motorState + "\"" +
         ",\"navigationDecision\":\"" + _data.navigationDecision + "\"" +
         ",\"commandSequence\":" + String(_lastCommandSequence) +
         ",\"softApIp\":\"" + _data.softApIp + "\"" +
         ",\"localHostname\":\"" + _data.localHostname + "\"" +
         ",\"mdnsActive\":" + jsonBool(_data.mdnsActive) +
         ",\"staConfigured\":" + jsonBool(_data.staConfigured) +
         ",\"staSsid\":\"" + jsonEscape(_data.staSsid) + "\"" +
         ",\"staStatus\":\"" + _data.staStatus + "\"" +
         ",\"staConnected\":" + jsonBool(_data.staConnected) +
         ",\"staIp\":\"" + _data.staIp + "\"" +
         ",\"staRssi\":" + String(_data.staRssi) +
         ",\"staSignalQuality\":" + String(_data.staSignalQuality) +
         "}";
  _server.send(200, "application/json", json);
}
