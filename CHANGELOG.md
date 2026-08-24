# Changelog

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
