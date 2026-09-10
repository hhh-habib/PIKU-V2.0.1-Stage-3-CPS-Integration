from pathlib import Path
import re
import subprocess
import unittest


ROOT = Path(__file__).resolve().parents[1]
CONFIG = (ROOT / "include" / "WiFiConfig.h").read_text(encoding="utf-8")
HEADER = (ROOT / "include" / "WebDashboard.h").read_text(encoding="utf-8")
SOURCE = (ROOT / "src" / "WebDashboard.cpp").read_text(encoding="utf-8")
MAIN = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")


def section(start: str, end: str) -> str:
    return SOURCE.split(start, 1)[1].split(end, 1)[0]


class WiFiPolicyStaticTests(unittest.TestCase):
    def test_no_lkg_boot_is_ap_only_without_compiled_fallback(self):
        startup = section("void WebDashboard::begin(", "void WebDashboard::loop(")
        load = section(
            "void WebDashboard::loadSavedStaCredentials()",
            "void WebDashboard::persistCandidateAsLkg()",
        )
        self.assertIn("#define PIKU_HOME_WIFI_SSID nullptr", CONFIG)
        self.assertIn("#define PIKU_HOME_WIFI_PASSWORD nullptr", CONFIG)
        self.assertNotIn("WiFiConfig::HOME_WIFI_SSID", MAIN)
        self.assertIn('getBool("validated", false)', load)
        self.assertIn("_staConfigured = _hasValidatedLkg", load)
        self.assertIn("WiFi.mode(_hasValidatedLkg ? WIFI_AP_STA : WIFI_AP)", startup)
        self.assertIn("WiFi.setAutoReconnect(false)", startup)

    def test_validated_lkg_reconnect_is_cooperative_and_gated(self):
        update = section("void WebDashboard::updateWiFi()", "void WebDashboard::refreshWiFiTelemetry(")
        self.assertIn("if (!_hasValidatedLkg)", update)
        self.assertIn("RobotConfig::WIFI_STA_RETRY_MS", update)
        self.assertLess(
            update.index("if (!_hasValidatedLkg)"),
            update.index("RobotConfig::WIFI_STA_RETRY_MS"),
        )

    def test_candidate_requires_stability_before_lkg_commit(self):
        update = section("void WebDashboard::updateWiFi()", "void WebDashboard::refreshWiFiTelemetry(")
        persist = section(
            "void WebDashboard::persistCandidateAsLkg()",
            "void WebDashboard::handleCandidateFailure(",
        )
        configure = section(
            "void WebDashboard::configureSta(",
            "void WebDashboard::loadSavedStaCredentials()",
        )
        self.assertNotIn("_preferences.putString", configure)
        self.assertIn("WiFiConfig::STA_STABILITY_CONFIRM_MS", update)
        self.assertIn("persistCandidateAsLkg()", update)
        self.assertIn('_preferences.putBool("validated", true)', persist)

    def test_failed_candidate_restores_lkg_or_ap_only(self):
        failure = section(
            "void WebDashboard::handleCandidateFailure(",
            "void WebDashboard::enterSoftApOnly()",
        )
        self.assertIn("if (_hasValidatedLkg)", failure)
        self.assertIn("_staSsid = _lkgSsid", failure)
        self.assertIn("_staPassword = _lkgPassword", failure)
        self.assertIn("beginStaAssociation()", failure)
        self.assertIn("enterSoftApOnly()", failure)

    def test_forget_erases_lkg_candidate_and_returns_to_ap(self):
        forget = section(
            "void WebDashboard::clearStaCredentials()",
            "void WebDashboard::updateWiFi()",
        )
        ap_only = section(
            "void WebDashboard::enterSoftApOnly()",
            "void WebDashboard::clearStaCredentials()",
        )
        self.assertIn('_preferences.remove("validated")', forget)
        self.assertIn("_hasValidatedLkg = false", forget)
        self.assertIn("enterSoftApOnly()", forget)
        self.assertIn("_candidatePending = false", ap_only)
        self.assertIn("WiFi.disconnect(false, true)", ap_only)
        self.assertIn("WiFi.mode(WIFI_AP)", ap_only)

    def test_arbitrary_profiles_use_dhcp_and_softap_stays_enabled(self):
        association = section(
            "void WebDashboard::beginStaAssociation()",
            "void WebDashboard::updateMdns(",
        )
        self.assertIn("_staSsid == WiFiConfig::COORDINATOR_SSID", association)
        self.assertIn("WiFi.config(IPAddress(), IPAddress(), IPAddress())", association)
        self.assertNotIn("WIFI_STA)", SOURCE)
        self.assertIn("WIFI_AP_STA", SOURCE)
        self.assertIn("WIFI_AP", SOURCE)


class RoboticsInvariantStaticTests(unittest.TestCase):
    def test_all_existing_http_routes_remain_registered(self):
        baseline = subprocess.run(
            ["git", "show", "HEAD:src/WebDashboard.cpp"],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=True,
        ).stdout
        route_pattern = re.compile(r'_server\.on\("([^"]+)"')
        self.assertEqual(
            sorted(set(route_pattern.findall(baseline)) - set(route_pattern.findall(SOURCE))),
            [],
        )

    def test_robotics_implementations_are_byte_preserved_from_head(self):
        paths = [
            "src/MotorController.cpp",
            "src/NavigationManager.cpp",
            "src/SensorManager.cpp",
            "src/SafetyManager.cpp",
            "src/ServoScanner.cpp",
            "src/DriveCommandHandler.cpp",
            "src/BuzzerManager.cpp",
            "include/PinConfig.h",
        ]
        for relative in paths:
            with self.subTest(path=relative):
                baseline = subprocess.run(
                    ["git", "show", f"HEAD:{relative}"],
                    cwd=ROOT,
                    text=True,
                    capture_output=True,
                    check=True,
                ).stdout
                current = (ROOT / relative).read_text(encoding="utf-8")
                self.assertEqual(
                    current.replace("\r\n", "\n"),
                    baseline.replace("\r\n", "\n"),
                )

    def test_manual_auto_stop_guards_remain_present(self):
        self.assertIn('command == "STOP" || _data.controlMode == "MANUAL"', SOURCE)
        self.assertIn("sequence <= _lastCommandSequence", SOURCE)
        self.assertIn('if (command != "STOP")', SOURCE)
        self.assertIn("Apply the operator's fail-safe STOP before sensor", MAIN)
        self.assertRegex(MAIN, r'controlMode\s*==\s*"MANUAL"')
        self.assertIn("navigation.updateAuto()", MAIN)

    def test_existing_telemetry_keys_are_not_removed(self):
        baseline = subprocess.run(
            ["git", "show", "HEAD:src/WebDashboard.cpp"],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=True,
        ).stdout

        def emitted_json_keys(source: str) -> set[str]:
            escaped_quote = chr(92) + chr(34)
            parts = source.split(escaped_quote)
            return {
                part
                for index, part in enumerate(parts[:-1])
                if re.fullmatch(r"[A-Za-z0-9_]+", part)
                and parts[index + 1].lstrip().startswith(":")
            }

        self.assertEqual(
            sorted(emitted_json_keys(baseline) - emitted_json_keys(SOURCE)),
            [],
        )


if __name__ == "__main__":
    unittest.main()
