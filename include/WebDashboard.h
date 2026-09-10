#ifndef WEBDASHBOARD_H
#define WEBDASHBOARD_H

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include "CoordinatorRegistrar.h"

struct DashboardData {
  unsigned long uptimeMs = 0;
  float temperature = 0.0f;
  float humidity = 0.0f;
  int gasValue = 0;
  int gasFilteredValue = 0;
  float frontDistance = 0.0f;
  bool distanceValid = false;
  String ultrasonicState = "CLEAR_NO_ECHO";
  unsigned long distanceSampleSequence = 0;
  int servoAngle = 90;
  String scanOrientation = "FRONT";
  bool manualInspectionObstacle = false;
  String manualInspectionOrientation = "NONE";
  bool mq2Warmup = true;
  bool flameDetected = false;
  bool irObstacleDetected = false;
  bool nearObstacleHazard = false;
  String nearObstacleSource = "NONE";
  bool ultrasonicWarning = false;
  String motorState = "STOP";
  String navigationDecision = "IDLE";
  String gasStatus = "SAFE";
  String safetyState = "SAFE";
  String alarmReason = "NONE";
  String alarmSoundState = "ENABLED";
  String buzzerState = "OFF";
  String controlMode = "AUTO";
  String turnMode = "PIVOT";
  String softApIp = "0.0.0.0";
  String localHostname = "piku.local";
  bool mdnsActive = false;
  bool staConfigured = false;
  String staSsid = "";
  String staStatus = "NOT_CONFIGURED";
  bool staConnected = false;
  String staIp = "0.0.0.0";
  int staRssi = 0;
  int staSignalQuality = 0;
};

enum class ManualSensorHeadCommand {
  None,
  Left,
  Front,
  Right
};

class WebDashboard {
public:
  WebDashboard();
  void begin(const char* ssid, const char* password);
  void loop();
  void setData(const DashboardData& data);
  void setNavigationDecision(const String& decision);
  void setControlMode(const String& mode);
  void setTurnMode(const String& mode);
  void setPendingCommand(const String& command);
  const String& getControlMode() const;
  const String& getTurnMode() const;
  const String& getPendingCommand() const;
  ManualSensorHeadCommand consumeManualSensorHeadCommand();
  bool isAlarmEnabled() const;
  bool isAlarmMuted() const;
  bool consumeAlarmTestRequest();
  unsigned long modeCommandCounter() const;
  unsigned long lastCommandReceivedMs() const;
  IPAddress localIP() const;

private:
  WebServer _server;
  CoordinatorRegistrar _coordinatorRegistrar;
  DashboardData _data;
  bool _initialized;
  Preferences _preferences;
  enum class StaState {
    NotConfigured,
    Connecting,
    Connected,
    AuthFailed,
    NoAp,
    Disconnected,
    Scanning
  };
  StaState _staState;
  bool _staConfigured;
  bool _staConnectStarted;
  bool _scanStarted;
  bool _lastStaConnected;
  bool _mdnsStarted;
  String _staSsid;
  String _staPassword;
  String _lkgSsid;
  String _lkgPassword;
  bool _hasValidatedLkg;
  bool _candidatePending;
  unsigned long _candidateConnectedSinceMs;
  unsigned long _lastStaAttemptMs;
  bool _alarmEnabled;
  bool _alarmMuted;
  bool _alarmTestRequested;
  unsigned long _modeCommandCounter;
  unsigned long _lastCommandReceivedMs;
  unsigned long _lastCommandSequence;
  unsigned long _lastWiFiUpdateMs;
  unsigned long _lastWiFiTelemetryMs;
  String _pendingCommand;
  ManualSensorHeadCommand _pendingManualSensorHeadCommand;
  struct WiFiTelemetryCache {
    String softApIp = "0.0.0.0";
    String localHostname = "piku.local";
    bool mdnsActive = false;
    bool staConfigured = false;
    String staSsid = "";
    String staStatus = "NOT_CONFIGURED";
    bool staConnected = false;
    String staIp = "0.0.0.0";
    int staRssi = 0;
    int staSignalQuality = 0;
  } _wifiTelemetry;

  void handleRoot();
  void handleCss();
  void handleJs();
  void handleData();
  void handlePing();
  void handleCorsPreflight();
  void handleMode();
  void handleTurnMode();
  void handleCommand();
  void handleSensorHead();
  void handleAlarmEnable();
  void handleAlarmMute();
  void handleAlarmTest();
  void handleWifiScan();
  void handleWifiConnect();
  void handleWifiForget();
  void handleModeAuto();
  void handleModeManual();
  void handleControlForward();
  void handleControlBackward();
  void handleControlLeft();
  void handleControlRight();
  void handleControlStop();
  void applyMode(const String& mode);
  void applyTurnMode(const String& mode);
  void applyCommand(const String& command, unsigned long sequence = 0, bool sequenced = false);
  void configureSta(const String& ssid, const String& password, bool persist);
  void loadSavedStaCredentials();
  void persistCandidateAsLkg();
  void handleCandidateFailure(unsigned long now);
  void enterSoftApOnly();
  void clearStaCredentials();
  void updateWiFi();
  void refreshWiFiTelemetry(bool force = false);
  void applyCachedWiFiTelemetry();
  void beginStaAssociation();
  void updateMdns(bool staConnected);
  void setStaStateFromWiFiStatus();
  const char* staStateName(StaState state) const;
  void sendWifiScanJson();
  int calculateSignalQuality(int rssi) const;
  void addCoordinatorCors(const String& origin = "");
  void addReadCorsIfAllowed();
  bool coordinatorOriginAllowed(const String& origin) const;
  bool controlOriginAllowed();
  void sendOk();
  void sendJson();
};

#endif
