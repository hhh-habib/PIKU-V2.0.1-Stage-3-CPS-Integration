#ifndef WIFICONFIG_H
#define WIFICONFIG_H

#ifndef PIKU_HOME_WIFI_SSID
#define PIKU_HOME_WIFI_SSID ""
#endif

#ifndef PIKU_HOME_WIFI_PASSWORD
#define PIKU_HOME_WIFI_PASSWORD ""
#endif

namespace WiFiConfig {
  static constexpr const char* HOME_WIFI_SSID = PIKU_HOME_WIFI_SSID;
  static constexpr const char* HOME_WIFI_PASSWORD = PIKU_HOME_WIFI_PASSWORD;
}

#endif // WIFICONFIG_H
