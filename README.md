# PIKU V2.0.1 — Stage 3 CPS Integration

PIKU V2.0.1 is a mobile environmental inspection and autonomous robotics agent within the IUB-IRCPS distributed cyber-physical systems research platform.

This Stage 3 firmware preserves the robot's standalone MANUAL and AUTO capabilities while adding shared-Wi-Fi integration with CPS Node V1 for centralized telemetry, peer registration, coordinated visibility, and control through the `/cps` dashboard. PIKU remains usable independently when Node V1 is unavailable.

The research lead reported successful standalone, two-node, realme2pro, and full three-node physical validation on 11 September 2026. These were functional prototype observations, not instrumented latency, RF, accuracy, or reliability measurements.

## Study this repository

- [Software explanation](SOFTWARE_EXPLANATION.md) — a beginner-friendly guide to the robot, its standalone operation, and Stage 3 CPS integration.
- [Software algorithms](SOFTWARE_ALGORITHMS.md) — source-verified explanations and pseudocode for boot, MANUAL, AUTO, sensing, safety, telemetry, Wi-Fi, registration, CORS, and recovery.
- [Architecture diagrams](ARCHITECTURE_DIAGRAM.md) — Mermaid views of the internal firmware, control paths, networks, three-node platform, repository relationships, and research roadmap.
- [Stage 3 CPS physical validation](docs/STAGE3_CPS_PHYSICAL_VALIDATION.md) — the preserved evidence category, tested architectures, reported physical PASS, and scientific limits.

## How this repository fits into the CPS platform

- **PIKU V2.0.1 Stage 3** is the standalone-capable mobile CPS agent documented in this repository.
- **CPS Node V1 Stage 4** provides fixed sensing, peer coordination, and the centralized `/cps` dashboard.
- **PIKU 2.1 Stage 4** is the advanced standalone-capable mobile CPS agent.

Together, CPS Node V1, PIKU V2.0.1, and PIKU 2.1 form the research-lead-reported, physically validated three-node IUB-IRCPS platform. Shared Wi-Fi provides centralized visibility and control, while both robots retain their local sensing, safety, MANUAL/AUTO behavior, STOP, SoftAP, and direct operation paths.

## 1. What this repository is

This repository is the final ESP32 firmware source for PIKU V2.0.1 Stage 3 CPS Integration. It contains the robot-control firmware, embedded web dashboard, local network services, Node V1 compatibility layer, tests, and physical-validation record.

- Target: ESP32 DOIT DevKit V1
- Framework: Arduino for ESP32
- Build system: PlatformIO
- Stable CPS identity: `PIKU_2_0_1`
- Final branch: `master`
- Final tag: `v2.0.1-stage3-cps-final`

The system is a supervised research prototype. It is not certified industrial, fire, gas, or life-safety equipment.

## 2. Research context

IUB-IRCPS explores local, distributed sensing and autonomous robotics. The current platform combines a fixed coordinator with two independently capable mobile robots. Each robot keeps local sensing, safety, and autonomy; the coordinator adds shared visibility and operator control.

## 3. System role

PIKU V2.0.1 contributes:

- Mobile environmental inspection
- Manual and autonomous motion
- Local obstacle sensing and avoidance
- Local safety classification and STOP handling
- A directly reachable SoftAP dashboard
- Shared-Wi-Fi telemetry and control
- Periodic discovery and registration with CPS Node V1

Node V1 is optional for robot operation. Losing the coordinator does not disable boot, SoftAP, MANUAL, AUTO, sensing, safety, or STOP.

## 4. Standalone robot capabilities

- MANUAL drive with a 250 ms command refresh and 750 ms firmware deadman
- AUTO navigation with obstacle scanning, route selection, and recovery
- Servo-mounted LEFT, FRONT, and RIGHT ultrasonic inspection
- HC-SR04 short-range obstacle/range sensing
- DHT22 temperature and humidity reporting
- MQ-2 qualitative gas, smoke, and combustible-risk indication
- Flame and reflective IR proximity inputs
- TFT telemetry and warnings
- Physical buzzer alarms
- Local embedded browser dashboard

## 5. Stage 3 CPS integration

Stage 3 adds a narrow compatibility layer around the existing robot:

- Stable `/ping` identity
- Periodic Node V1 peer registration
- Legacy and shared-router coordinator discovery
- Exact-origin CORS for coordinator browser access
- DHCP support for arbitrary routers and hotspots
- Candidate-to-last-known-good Wi-Fi persistence

The motor, navigation, sensor, safety, servo, and dashboard behavior remain locally owned by PIKU.

## 6. System architecture

```text
                    realme2pro / local Wi-Fi
                             |
          +------------------+------------------+
          |                  |                  |
     CPS Node V1        PIKU V2.0.1       PIKU 2.1 Rev A
     Coordinator        Mobile Agent       Mobile Agent
          |
          +---- /cps centralized dashboard
          |
          +---- peer health / endpoints / telemetry

     Both mobile robots retain local autonomous operation.
     Node V1 adds coordination; it does not replace autonomy.
```

## 7. Communication architecture

PIKU serves local HTTP endpoints from both its SoftAP and, when connected, its STA address. Node V1 learns the PIKU address from periodic registration and uses PIKU's existing HTTP telemetry and control endpoints.

Registration and coordinator discovery run in an optional, low-priority core-0 task with bounded DNS and TCP waits. Registration failure does not reconnect Wi-Fi, change mode, create a movement command, or disable the local dashboard.

No cloud service is used.

## 8. Wi-Fi, SoftAP, and STA

### PIKU SoftAP

PIKU always starts its own access point and dashboard:

```text
http://192.168.4.1/
```

### Legacy IUB-IRCPS network

- CPS Node V1: `192.168.10.1`
- PIKU V2.0.1: `192.168.10.21`
- Subnet: `255.255.255.0`

The static `.21` address is used only when the saved SSID is `IUB-IRCPS`.

### Arbitrary Wi-Fi and realme2pro

Every other provisioned SSID uses DHCP. The assigned STA address can therefore change after reconnecting to a phone hotspot or router.

New credentials remain a RAM candidate until the connection stays established for three seconds. Only then are they stored as the validated last-known-good profile. A failed candidate restores the previous LKG or returns to AP-only mode. Forget Wi-Fi clears the profile and prevents repeated reconnect attempts when no valid profile exists.

## 9. Node V1 registration

While STA is connected, PIKU attempts registration every eight seconds:

```text
POST /api/peers/register
Content-Type: application/x-www-form-urlencoded
```

The form contains `node_id=PIKU_2_0_1`, schema version, capabilities, and uptime. Node V1 uses the TCP source address as the authoritative peer address; PIKU does not claim an address in the body.

Coordinator discovery supports:

1. `192.168.10.1` on `IUB-IRCPS`
2. Optional configured private IPv4 fallback
3. Bounded best-effort `node-v1.local`

mDNS is helpful but not mandatory.

## 10. Centralized `/cps` control

When Node V1 is available, PIKU appears as `PIKU_2_0_1` in the centralized `/cps` dashboard. The coordinator can read telemetry and issue the existing mode and movement commands over local Wi-Fi.

Control remains subject to PIKU's local rules:

- Directional movement remains MANUAL-only.
- STOP remains accepted in every mode.
- Critical local hazards can stop or block motion.
- AUTO navigation continues to execute on PIKU, not on Node V1.

## 11. Sensors and autonomy

`SensorManager` schedules ultrasonic, temperature, humidity, gas, flame, and IR inputs. `NavigationManager` performs local AUTO scanning and obstacle recovery. `ServoScanner` owns the installed scan geometry, including the physically established mirrored direction mapping.

MQ-2 values are raw/filtered qualitative indicators; calibrated gas concentration in ppm is not claimed. IR sensing depends on surface reflectivity, geometry, and ambient conditions. Ultrasonic readings are short-range prototype measurements and are not a calibrated positioning system.

## 12. Safety

- Manual commands expire after 750 ms without refresh.
- STOP is prioritized before lower-priority service work and remains available in AUTO.
- Mode changes interrupt active AUTO actions.
- Critical flame, gas-risk, or temperature states stop and block motion.
- Near-obstacle rules guard unsafe forward movement.
- Muting sound does not clear the underlying hazard state.

Operate only under supervision, with clear test space and an accessible physical power cutoff.

## 13. APIs

| Route | Purpose |
| --- | --- |
| `GET /ping` | Health and stable node identity |
| `GET /data` | Robot telemetry |
| `GET /mode?set=MANUAL|AUTO` | Mode command |
| `GET /cmd?move=FORWARD|BACKWARD|LEFT|RIGHT|STOP` | Movement command |
| `GET /turn-mode` | Pivot/spin selection |
| `GET /sensor-head` | Manual inspection direction |
| `POST /wifi/connect` | Start a candidate STA connection |
| `POST /wifi/forget` | Clear validated STA state |
| `GET /wifi/scan` | Asynchronous local Wi-Fi scan |

Existing alarm and compatibility routes are retained. `/ping`, `/data`, `/mode`, and `/cmd` support OPTIONS for trusted coordinator origins. Control endpoints do not use wildcard CORS.

## 14. Physical validation

The research lead reported a physical PASS for standalone PIKU V2.0.1 operation, including MANUAL, AUTO, STOP, direct SoftAP access, STA access, local sensing, and independent operation.

See [Stage 3 CPS physical validation](docs/STAGE3_CPS_PHYSICAL_VALIDATION.md) for the evidence boundary and results.

## 15. Three-node integration validation

The reported realme2pro session included:

- CPS Node V1
- PIKU V2.0.1
- PIKU 2.1 Rev A
- An operator phone/laptop using Node V1 `/cps`

Both robots appeared ONLINE, exposed telemetry, accepted `/cps` control, retained their own SoftAP/STA paths, and continued local MANUAL/AUTO behavior. No abnormal crash or reboot was observed during the reported session. Responsiveness was qualitative; no latency distribution was measured.

## 16. Related repositories

### Primary CPS components

- [CPS Node V1 — Stage 4 Coordinator Integration](https://github.com/hhh-habib/CPS-Node-V1-Stage-4-Coordinator-Integration) — fixed environmental sensing node, peer manager, primary coordinator, and `/cps` command-center host.
- [PIKU 2.1 Rev A — Stage 4 CPS Integration](https://github.com/hhh-habib/PIKU-2.1-Rev-A-Stage-4-CPS-Integration) — advanced ESP32-S3 autonomous mobile CPS agent cooperating with Node V1 and PIKU V2.0.1.
- **This repository: PIKU V2.0.1 — Stage 3 CPS Integration** — ESP32 autonomous mobile CPS agent integrated with the same Node V1 coordinator.

### Earlier PIKU V2.0.1 firmware

- [PIKU V2.0.1 Advanced Firmware](https://github.com/hhh-habib/PIKU-V2.0.1-Advanced-Firmware) — the earlier private firmware repository and preserved development history.

All related URLs and private visibility were verified before publication.

## 17. Repository structure

```text
.
|-- include/                    Firmware headers and configuration
|-- src/                        Firmware and embedded dashboard sources
|-- docs/                       Validation and communication records
|-- tests/                      Focused static regression tests
|-- README.md                   Project overview and research context
|-- SOFTWARE_EXPLANATION.md     Beginner-friendly software guide
|-- SOFTWARE_ALGORITHMS.md      Source-verified algorithm guide and pseudocode
|-- ARCHITECTURE_DIAGRAM.md     Mermaid architecture and roadmap diagrams
|-- CHANGELOG.md                Development and validation history
|-- AGENTS.md                   Local research-continuity instructions
|-- platformio.ini              Pinned build configuration
`-- .gitignore                  Generated/local-file exclusions
```

## 18. Build instructions

Install PlatformIO Core or use the PlatformIO IDE extension, then run:

```sh
pio run -t clean
pio run
python -m unittest discover -s tests -v
git diff --check
```

For supervised upload to the correct connected board:

```sh
pio run -t upload --upload-port <PORT>
```

The private repository intentionally preserves the operational `include/Secrets.h` needed to restore the physically tested system. Never make the repository public without removing or rotating credentials and reviewing history.

## 19. Limitations

- No measured latency distribution or maximum control RTT
- No formal RF range, packet-loss, or reliability experiment
- No calibrated MQ-2 ppm result
- No industrial certification or safety rating
- No authenticated or encrypted control transport
- No alternate-radio subsystem or automatic wireless failover
- No SLAM, mapping, odometry, or global localization
- No multi-operator control arbitration

Use the HTTP dashboard only on a trusted, supervised local network.

## CPS Research Roadmap

```text
PIKU V1
  -> early mobile robotics platform
PIKU V2.0
  -> ESP32 networked environmental robot
PIKU V2.0.1
  -> improved autonomous sensing and inspection platform
PIKU V2.0.1 Stage 3
  -> Node V1-compatible mobile CPS agent
CPS Node V1
  -> fixed environmental sensing and coordination
PIKU 2.1 Rev A
  -> advanced ESP32-S3 mobile platform
PIKU 2.1 Stage 4
  -> advanced CPS mobile agent

CURRENT MILESTONE
Node V1 + PIKU V2.0.1 + PIKU 2.1
  -> research-lead-reported physical PASS for a three-node distributed CPS

FUTURE RESEARCH
  -> stronger localization
  -> odometry and mapping
  -> camera and edge perception
  -> TinyML and visual intelligence
  -> multi-agent mission coordination
  -> improved hazard localization
  -> custom PCB and product-oriented hardware
  -> industrial sensing improvements
  -> measured latency, RF, and reliability experiments
  -> Raspberry Pi and ROS 2 generation
  -> SLAM and higher-level autonomous coordination
```

Future items are planned research directions, not implemented capabilities.

## 21. Research role and author

**Md Habibur Rahman Habib**  
Research Assistant  
First Author and Chief Robotics Engineer

Part of the Intelligent Robotics and Cyber-Physical Systems research platform.
