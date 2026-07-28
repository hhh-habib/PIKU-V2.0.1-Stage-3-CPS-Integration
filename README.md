# PIKU V2.0.1 Advanced Firmware

## 1. Project overview

PIKU is a developing cyber-physical environmental inspection robotic platform. This repository contains the ESP32 firmware that coordinates locomotion, autonomous obstacle handling, directed ultrasonic inspection, environmental sensing, local visualization, alarms, and browser-based operation.

The firmware targets controlled research, education, and prototype demonstrations. It is not a certified industrial, fire, gas, or life-safety system.

## 2. Current version and status

- Version: PIKU V2.0.1 Advanced
- PlatformIO environment: `esp32doit-devkit-v1`
- Framework: Arduino for ESP32
- Status: physically tested in Manual and Auto modes
- Release branch: `main`

The final project builds successfully without compiler warnings. See [docs/TESTING.md](docs/TESTING.md) for the recorded test scope and limitations.

## 3. Major firmware capabilities

- Manual and autonomous drive modes
- L298N four-input motor direction control
- Pivot and spin turning modes
- Servo-mounted HC-SR04 ultrasonic scanning
- Manual LEFT, FRONT, and RIGHT inspection
- Interactive browser radar and live telemetry
- DHT22 temperature and humidity monitoring
- MQ-2 filtered gas monitoring with warm-up state
- Flame and close-range IR obstacle inputs
- Physical buzzer, TFT alerts, and browser warnings
- SoftAP dashboard plus Home Wi-Fi station operation
- Central safety classification and motion blocking
- Autonomous obstacle scanning, route selection, and recovery

## 4. Manual and autonomous operating modes

In `MANUAL`, dashboard commands are routed through `DriveCommandHandler` to `MotorController`. STOP remains immediate. Critical hazards block motion, and front obstacle checks reject unsafe forward movement.

When a drive command is requested while the ultrasonic head is facing sideways, the motors stay stopped, the head returns to FRONT, the existing 700 ms settling interval completes, and a fresh front sample is evaluated before the pending command is accepted or rejected.

In `AUTO`, `NavigationManager` acquires front distance samples, advances when the route is clear, scans LEFT/FRONT/RIGHT when obstructed, selects a valid clearer route, and performs the established near-obstacle recovery sequence. Auto scanning and route decisions use the existing `ServoScanner` left/right semantics.

## 5. Manual LEFT / FRONT / RIGHT ultrasonic inspection

The Manual sensor-head controls use logical directions from PIKU's own forward-facing perspective:

- LOOK LEFT inspects PIKU's physical left side.
- LOOK FRONT centers the head.
- LOOK RIGHT inspects PIKU's physical right side.

Each operation stops the drive motors, moves the existing servo, waits for settling, requests a fresh ultrasonic sample, and publishes a confirmed inspection orientation. The mechanically mirrored Manual installation keeps physical servo actuation separate from the logical direction used by the dashboard, radar, and warning text.

A valid sample at or below 7 cm produces a directional inspection warning and activates the physical hazard buzzer. Side inspection warnings remain separate from Auto navigation and are not classified as front obstacles.

## 6. Interactive ultrasonic radar

The web dashboard renders the active scan orientation, logical servo angle, fresh distance samples, and short-lived radar points. LEFT, FRONT, and RIGHT presentation follows the logical inspection direction even though the Manual servo mounting requires mirrored physical actuation.

The radar consumes the existing `/data` telemetry stream; it does not control the servo directly.

## 7. Environmental and safety monitoring

`SensorManager` schedules and caches:

- HC-SR04 ultrasonic distance
- DHT22 temperature and humidity
- MQ-2 raw and filtered ADC values
- Flame sensor state
- IR obstacle state

`SafetyManager` classifies caution, warning, near-obstacle, and critical states. Critical flame, high-risk gas, or critical-temperature hazards stop and block motion. Near front obstacles and ultrasonic warnings block unsafe forward movement according to the existing safety rules.

Alarm truth is independent from sound control. Muting silences the physical/browser alarm output but does not clear hazard state, dashboard warnings, TFT warnings, or motor blocking.

## 8. SoftAP and Home Wi-Fi dashboard access

The ESP32 starts its local SoftAP and serves the dashboard directly. Connect to the configured PIKU access point, then open:

```text
http://192.168.4.1/
```

Home Wi-Fi can be scanned, configured, saved, reconnected, and cleared through the dashboard. Station credentials are stored at runtime using ESP32 Preferences. The compile-time Home Wi-Fi fallback values in `include/WiFiConfig.h` are intentionally empty.

Do not hard-code personal Home Wi-Fi credentials. Configure them through the supported dashboard provisioning flow. The SoftAP bootstrap credential in `src/main.cpp` is a device default and should be changed or externalized before deployment outside a controlled environment.

## 9. Software architecture and major classes

- `main.cpp`: top-level setup, service loop, Manual coordination, telemetry, and mode transitions
- `NavigationManager`: Auto navigation, scanning, obstacle recovery, and route selection
- `MotorController`: L298N motor direction and motor-state ownership
- `DriveCommandHandler`: Manual command validation and dispatch
- `ServoScanner`: the single servo abstraction for center/left/right/arbitrary positioning
- `SensorManager`: scheduled sensing and coherent sensor snapshots
- `SafetyManager`: hazard classification and motion-blocking decisions
- `BuzzerManager`: non-blocking physical alarm patterns and mute/test behavior
- `DisplayManager`: ST7789 telemetry and warning presentation
- `DashboardPublisher`: telemetry synchronization for dashboard, TFT, and serial output
- `WebDashboard`: SoftAP/station networking, HTTP routes, JSON telemetry, provisioning, and command intake
- `WebDashboardAssets`: compiled dashboard HTML, CSS, JavaScript, and radar interface

## 10. Hardware platform

- ESP32 DOIT DevKit V1
- L298N motor driver and mobile chassis
- Servo-mounted HC-SR04 ultrasonic sensor
- DHT22 temperature/humidity sensor
- MQ-2 gas sensor through a voltage divider
- Digital flame sensor
- Digital IR obstacle sensor
- GPIO-driven buzzer
- ST7789 TFT display

## 11. GPIO overview

| Function | GPIO |
| --- | ---: |
| TFT CS | 5 |
| TFT DC | 22 |
| TFT RST | 4 |
| TFT SCK | 18 |
| TFT MOSI | 23 |
| Right motor IN1 / IN2 | 26 / 27 |
| Left motor IN1 / IN2 | 16 / 17 |
| Servo signal | 13 |
| HC-SR04 trigger / echo | 32 / 34 |
| DHT22 data | 21 |
| MQ-2 analog input | 35 |
| Buzzer output | 33 |
| Flame input | 36 |
| IR obstacle input | 39 |
| Reserved future motor PWM | 25 / 14 |

GPIO34, GPIO35, GPIO36, and GPIO39 are input-only on the ESP32. GPIO25 and GPIO14 remain reserved and are not used by the present firmware.

## 12. PlatformIO build instructions

Install PlatformIO Core or use the PlatformIO IDE extension, then run from the repository root:

```sh
pio run
```

For a clean verification:

```sh
pio run --target clean
pio run
```

Dependencies are declared in `platformio.ini` and are resolved by PlatformIO.

## 13. Firmware upload instructions

Connect the correct ESP32 board, verify the serial port and wiring, keep the chassis safely elevated, and run:

```sh
pio run --target upload
```

Uploading is intentionally separate from building. No firmware was uploaded as part of this repository publication.

## 14. Dashboard access instructions

1. Power the PIKU controller safely.
2. Connect a phone or computer to the configured PIKU SoftAP.
3. Open `http://192.168.4.1/`.
4. Use Manual mode for directed driving and sensor-head inspection.
5. Use the Wi-Fi panel to provision Home Wi-Fi when needed.
6. Switch to Auto only in a controlled test area with an accessible power cutoff.

The browser must remain connected to the robot's network path to receive telemetry and issue commands.

## 15. Safety and wiring notes

- Verify the GPIO map against the installed hardware before power-up.
- Use the required voltage divider on the MQ-2 analog path.
- Confirm the HC-SR04 echo signal is safe for the ESP32 input.
- Tune the IR module physically for the installed chassis.
- Keep grounds common and use a power arrangement suitable for motors, servo, sensors, and ESP32.
- Keep a manual power cutoff available during motion tests.
- Do not rely on this prototype as certified safety equipment.

## 16. Testing status

The current build has been physically tested in both Manual and Auto modes, including motor control, autonomous navigation, servo scanning, three-direction Manual inspection, radar direction agreement, continuous 7 cm inspection alarms, recenter-before-driving safety, environmental warning paths, TFT presentation, buzzer operation, and SoftAP/Home Wi-Fi dashboard access.

Testing was functional prototype testing, not formal certification or calibrated performance validation. No reset was observed during the reported final test session.

## 17. Repository structure

```text
.
|-- include/              Firmware headers and configuration
|-- src/                  Firmware and compiled dashboard sources
|-- lib/                  PlatformIO local-library directory
|-- docs/TESTING.md       Final physical-test record
|-- platformio.ini        Board, framework, and dependencies
|-- CHANGELOG.md          Development history
|-- .gitignore            Publication exclusions
`-- README.md             Project and operating documentation
```

Generated builds, Git metadata, backups, editor state, archives, credentials, and firmware binaries are excluded.

## 18. Future development direction

- Calibrate MQ-2 response with the installed divider and target environment.
- Update and validate the complete hardware schematic.
- Evaluate optional ENA/ENB PWM using the reserved pins.
- Add host-side tests for deterministic safety and navigation logic.
- Externalize the SoftAP bootstrap credential for deployment workflows.
- Expand documented environmental inspection experiments without overstating sensor accuracy.

## 19. Author and research role

**Md Habibur Rahman Habib**  
Research Assistant  
First Author and Chief Robotics Engineer

PIKU is being developed as a cyber-physical environmental inspection robotics research platform.
