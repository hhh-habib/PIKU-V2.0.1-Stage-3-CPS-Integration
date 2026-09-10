from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
WEB = (ROOT / "src" / "WebDashboard.cpp").read_text(encoding="utf-8")
REGISTRAR = (ROOT / "src" / "CoordinatorRegistrar.cpp").read_text(encoding="utf-8")
WIFI_CONFIG = (ROOT / "include" / "WiFiConfig.h").read_text(encoding="utf-8")
ROBOT_CONFIG = (ROOT / "include" / "RobotConfig.h").read_text(encoding="utf-8")


def section(source: str, start: str, end: str) -> str:
    return source.split(start, 1)[1].split(end, 1)[0]


class NodeV1CompatibilityStaticTests(unittest.TestCase):
    def test_ping_exposes_stable_additive_identity(self):
        ping = section(
            WEB,
            "void WebDashboard::handlePing()",
            "void WebDashboard::handleCorsPreflight()",
        )
        self.assertRegex(ROBOT_CONFIG, r'NODE_ID\s*=\s*"PIKU_2_0_1"')
        self.assertIn("RobotConfig::NODE_ID", ping)
        self.assertIn("node_ms", ping)
        self.assertIn("telemetry_age_ms", ping)

    def test_registration_matches_frozen_node_v1_form_contract(self):
        self.assertIn('"/api/peers/register"', WIFI_CONFIG)
        self.assertIn('String("node_id=") + RobotConfig::NODE_ID', REGISTRAR)
        self.assertIn('"&schema_version=1.0"', REGISTRAR)
        self.assertIn('"&capabilities=wifi_http%2Ctelemetry%2Cmanual%2Cauto"', REGISTRAR)
        self.assertIn('"&uptime_ms="', REGISTRAR)
        self.assertNotRegex(REGISTRAR, r"(?:^|[&?])ip=")
        self.assertIn("application/x-www-form-urlencoded", REGISTRAR)

    def test_registration_is_low_frequency_bounded_and_off_control_loop(self):
        self.assertIn("xTaskCreatePinnedToCore", REGISTRAR)
        self.assertRegex(REGISTRAR, r"tskIDLE_PRIORITY\s*\+\s*1[\s\S]*?\n\s*0\);")
        self.assertRegex(ROBOT_CONFIG, r"COORDINATOR_REGISTRATION_INTERVAL_MS\s*=\s*8000")
        self.assertRegex(ROBOT_CONFIG, r"COORDINATOR_MDNS_TIMEOUT_MS\s*=\s*250")
        self.assertRegex(ROBOT_CONFIG, r"COORDINATOR_CONNECT_TIMEOUT_MS\s*=\s*200")
        self.assertRegex(ROBOT_CONFIG, r"COORDINATOR_RESPONSE_TIMEOUT_MS\s*=\s*350")
        web_loop = section(WEB, "void WebDashboard::loop()", "void WebDashboard::setData(")
        self.assertNotIn("sendRegistration", web_loop)
        self.assertNotIn("queryHost", web_loop)

    def test_registration_failure_cannot_reconfigure_or_control_robot(self):
        for forbidden in (
            "WiFi.begin",
            "WiFi.disconnect",
            "WiFi.mode",
            "applyCommand",
            "setPendingCommand",
            "MotorController",
            "NavigationManager",
        ):
            self.assertNotIn(forbidden, REGISTRAR)
        self.assertIn(
            "if (!_staConnected || WiFi.status() != WL_CONNECTED) return false",
            REGISTRAR,
        )
        self.assertIn("if (_staConnected && registered)", REGISTRAR)
        self.assertIn(
            "Failure to create this optional worker leaves the standalone robot intact",
            REGISTRAR,
        )

    def test_discovery_has_legacy_mdns_and_private_ipv4_paths(self):
        self.assertIn("WiFiConfig::COORDINATOR_GATEWAY", REGISTRAR)
        self.assertRegex(
            WIFI_CONFIG,
            r"COORDINATOR_GATEWAY\[4\]\s*=\s*\{192, 168, 10, 1\}",
        )
        self.assertIn("PIKU_COORDINATOR_IPV4", WIFI_CONFIG)
        self.assertIn('COORDINATOR_MDNS_HOST = "node-v1"', WIFI_CONFIG)
        self.assertIn("if (!mdnsAvailable) return IPAddress()", REGISTRAR)
        self.assertIn("isPrivateIpv4(configuredIp)", REGISTRAR)

    def test_dynamic_cors_is_exact_and_supports_required_preflight(self):
        self.assertNotIn('Access-Control-Allow-Origin", "*"', WEB)
        self.assertIn("WiFiConfig::COORDINATOR_ORIGIN", WEB)
        self.assertIn("WiFiConfig::COORDINATOR_MDNS_ORIGIN", WEB)
        self.assertIn("_coordinatorRegistrar.activeCoordinatorIp()", WEB)
        self.assertIn('origin == String("http://") + coordinatorIp.toString()', WEB)
        self.assertIn('"Access-Control-Allow-Methods", "GET, OPTIONS"', WEB)
        for route in ("/data", "/ping", "/mode", "/cmd"):
            self.assertIn(f'_server.on("{route}", HTTP_OPTIONS', WEB)

    def test_softap_and_legacy_static_address_are_preserved(self):
        self.assertRegex(
            WIFI_CONFIG,
            r"COORDINATOR_STA_IP\[4\]\s*=\s*\{192, 168, 10, 21\}",
        )
        self.assertIn('COORDINATOR_SSID = "IUB-IRCPS"', WIFI_CONFIG)
        self.assertIn("WiFi.softAP(ssid, password)", WEB)
        association = section(
            WEB,
            "void WebDashboard::beginStaAssociation()",
            "void WebDashboard::updateMdns(",
        )
        self.assertIn("WiFiConfig::COORDINATOR_STA_IP", association)
        self.assertIn("WiFi.config(IPAddress(), IPAddress(), IPAddress())", association)


if __name__ == "__main__":
    unittest.main()
