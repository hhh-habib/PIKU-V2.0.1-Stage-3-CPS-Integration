# Changelog

## Stage 3 CPS final freeze and three-node validation - 2026-09-11

- Recorded the research-lead-reported physical PASS for standalone PIKU V2.0.1, two-node Node V1 integration, realme2pro DHCP/registration, and the full Node V1 + PIKU V2.0.1 + PIKU 2.1 Rev A session.
- Reported both robots ONLINE in `/cps`, telemetry and control for both mobile agents, MANUAL/AUTO/STOP operation, independent SoftAP/STA access, and no abnormal crash or reboot during the integration session.
- Preserved qualitative responsiveness as an observation; no measured latency distribution, RF range, packet-loss, or reliability claim was added.
- Added the final Stage 3 README, beginner-friendly software explanation, physical-validation record, related repository links, CPS roadmap, and generated-file exclusions.
- Prepared the physically tested firmware for an annotated private-repository freeze without changing motor, AUTO, MANUAL, servo, ultrasonic, sensing, safety, STOP, dashboard, Node V1 compatibility, Wi-Fi LKG, or legacy `.21` behavior.

## Stage 3C CPS Node V1 compatibility patch - 2026-09-11

- Added periodic `PIKU_2_0_1` registration with the frozen Node V1 `/api/peers/register` form contract. Discovery keeps the IUB gateway, supports bounded best-effort `node-v1.local`, and accepts an optional configured RFC1918 IPv4 fallback.
- Isolated DNS/TCP registration work in an optional low-priority core-0 task with bounded waits. Registration failure does not reconnect Wi-Fi or enter robot control paths.
- Replaced immediate Wi-Fi credential persistence with a RAM candidate and validated last-known-good policy. A candidate must remain associated for 3 seconds before NVS commit; failure restores the prior LKG or returns to AP-only.
- Preserved static `192.168.10.21` only for `IUB-IRCPS`; all other provisioned networks use DHCP. Forget Wi-Fi clears the validation marker and returns to AP-only without reconnect churn.
- Added exact-origin CORS for the legacy coordinator, `node-v1.local`, and the private IP of the last successful registration, including OPTIONS handling for `/ping`, `/data`, `/mode`, and `/cmd`.
- Preserved the existing SoftAP/dashboard routes, additive `/ping` identity, telemetry fields, Manual/Auto/STOP logic, motor/navigation/sensor/safety/servo implementations, and absence of an nRF subsystem in this firmware.
- Passed 17 focused static regression tests, `git diff --check`, and a clean PlatformIO build at 50,240 bytes RAM and 965,897 bytes flash. No firmware was uploaded and no physical/network validation was performed.

## Stage 3B central CPS network integration - 2026-09-08

- Configured the existing station path for the `IUB-IRCPS` coordinator network with static STA address `192.168.10.21`, gateway/DNS `192.168.10.1`, and subnet `255.255.255.0` while retaining the existing SoftAP and AP+STA behavior.
- Added the coordinator-compatible `PIKU_2_0_1` identity and `/ping` health endpoint with node uptime and telemetry-age reporting.
- Reused `/data` for central telemetry and added only coordinator-origin CORS response headers for `/data`, `/ping`, and accepted coordinator control responses.
- Preserved no-`Origin` local/API requests, accepted the existing direct dashboard origins, and rejected unrelated browser origins on state-changing routes.
- Kept the existing non-blocking Wi-Fi service/retry cadence and all motor, navigation, sensor, alarm, TFT, dashboard, timing, and safety paths unchanged; no nRF24 support was added.
- Passed a clean PlatformIO build without compiler warnings at 50,176 bytes RAM and 959,809 bytes flash. No firmware was uploaded and no physical/network validation was performed.

## Communication responsiveness audit - 2026-08-25

- Changed dashboard telemetry from 300 ms interval polling to response-driven 450 ms polling and removed drive-command-triggered telemetry requests.
- Added coalesced, sequenced Manual command requests so STOP bypasses in-flight directions and stale directions cannot apply after a newer STOP.
- Removed the 140 ms short-press release delay, prioritized pending STOP before sensor/TFT work, and preserved the 250 ms heartbeat plus 750 ms dead-man timeout.
- Throttled cached Wi-Fi status/IP/RSSI processing to 1 second, serviced HTTP first, and disabled Wi-Fi modem sleep in favor of robot control responsiveness.
- Reduced fast-loop `String` copies, retained all existing routes/features, and documented findings, request-rate calculations, build results, safety analysis, and physical tests in `docs/COMMUNICATION_LATENCY_AUDIT.md`.
- Physically validated the optimized firmware on PIKU V2.0.1: dashboard control, movement commands, and STOP/release operated correctly; the previously problematic communication latency was not observed and no obvious regression was found in the tests performed.

## Corrective finalization - 2026-08-19

### Safety and control corrections

- Added a 750 ms firmware Manual-drive deadman, refreshed by the dashboard every 250 ms while a direction is held.
- Made operator STOP available in Auto and interruptible across forward, scan, reverse, turn, recovery, and settling paths; Auto STOP stays latched until a deliberate mode command.
- Made mode changes abort an active Auto sequence before later motion steps can execute.
- Corrected Auto radar presentation to report logical robot-left/robot-right directions while preserving established mirrored servo mechanics.
- Configured the documented active buzzer for simple ON/OFF output while retaining existing alarm windows.

### Reproducibility and publication

- Moved the SoftAP bootstrap configuration into `include/Secrets.h`, retained `include/Secrets.example.h` as a safe reference/template, and later tracked the operational header so authorized fresh clones of the private competition/recovery repository are complete. The repository must not be made public without first reviewing, removing, or rotating private credentials.
- Pinned the Espressif32 platform, Arduino framework package, and declared libraries in `platformio.ini`.
- Preserved the permissive HC-SR04 clean no-echo/out-of-range policy and DHT22 last-known-value behavior, with their limitations documented.
- Removed generated/editor/boilerplate material from the active repository and moved 18 firmware snapshots into an ignored, checksummed provenance archive.
- Recovered historical software documentation from annotated tag `v2.0.1` into the ignored local archive.
- Preserved `v2.0.1` as the historical release and `v2.0.1-advanced` as the audited Advanced baseline; corrective work follows the baseline on `main` without rewriting history.

## v2.0.1 - Enhanced Inspection, Safety and Obstacle Recovery Upgrade

### Added

- Flame sensor support on GPIO36 as a critical safety input.
- IR obstacle sensor support on GPIO39 as a close-range backup obstacle input.
- SafetyManager classification for critical hazards, caution states, near-obstacle hazards, forward-only blocking, and alarm reasons.
- BuzzerManager for GPIO33 physical buzzer output with non-blocking caution, hazard, critical, and test patterns.
- Dashboard alarm endpoints for enabling, muting, and testing alarm sound.
- Dashboard telemetry for safety state, alarm reason, alarm sound state, buzzer state, flame state, IR state, near-obstacle state, and ultrasonic warning state.
- AUTO near-obstacle recovery that stops, warns, reverses, scans left/right using the existing servo-mounted HC-SR04, turns toward the clearer path, and resumes autonomous movement.
- MANUAL forward blocking for near-obstacle hazards while preserving backward/left/right escape commands.

### Changed

- Critical safety stop is limited to flame, MQ-2 high-risk gas, and critical high temperature.
- IR obstacle detection no longer contributes to permanent critical safety stop.
- MQ-2 telemetry now documents that GPIO35 receives the divided analog voltage and still requires calibration.
- TFT warning views now distinguish critical hazards from near-obstacle recovery warnings.

### Preserved

- Existing motor direction pins and timing behavior.
- GPIO25 and GPIO14 reserved for future ENA/ENB PWM.
- Existing servo scan angles: center 90, left 160, right 20.
- HC-SR04 as the primary navigation and path-selection sensor.
- Existing MQ-2 threshold values pending calibration.

### Documentation Notes

- Repository identity is `PIKU-V2.0.1-Advanced-Firmware`.
- The physical diagram documents an HC-SR04 echo divider, but installed ratio/voltage verification remains pending.
- Earlier research-paper planning is preserved in the historical `v2.0.1` release record rather than presented as active-release work.
