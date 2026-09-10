# PIKU V2.0.1 Stage 3 — Simple Software Explanation

## What is PIKU V2.0.1?

PIKU V2.0.1 is a small mobile robot built around an ESP32. It can move, look for nearby obstacles, show sensor information, warn about possible hazards, and provide a web dashboard.

## What is Stage 3?

Stage 3 keeps the existing robot behavior and connects it to CPS Node V1 over local Wi-Fi. Node V1 can see PIKU's telemetry and send commands from its `/cps` dashboard.

## What is a CPS?

CPS means cyber-physical system. Software, networking, sensors, and physical machines work together. In this project, Node V1 and the two PIKU robots exchange information, but each robot still controls its own hardware.

## Why does PIKU work alone?

Motor control, AUTO navigation, sensing, safety decisions, alarms, and STOP all run inside PIKU. Node V1 is an optional coordinator. PIKU does not wait for Node V1 before it can start or operate.

## What happens when Node V1 is available?

PIKU connects to the same local Wi-Fi network, finds Node V1, and registers itself. Node V1 then knows PIKU's current network address and can show it in `/cps`.

## What is SoftAP?

SoftAP means the ESP32 creates its own Wi-Fi access point. A phone or laptop can connect directly to PIKU and open:

```text
http://192.168.4.1/
```

This direct path remains available even if Node V1 or the shared router is unavailable.

## What is STA?

STA means station mode. In this mode PIKU joins another Wi-Fi network, such as `IUB-IRCPS`, a local router, or the `realme2pro` hotspot.

## What is DHCP?

DHCP is how a router automatically gives a device an IP address. On `realme2pro` and other ordinary networks, PIKU's address may change after a reconnect. On the legacy `IUB-IRCPS` network, PIKU keeps the required static address `192.168.10.21`.

## How are Wi-Fi settings protected?

A newly entered Wi-Fi profile is first treated as a candidate. PIKU saves it as the last-known-good profile only after the connection remains successful for three seconds. If the candidate fails, PIKU restores the previous working profile or returns to SoftAP-only mode.

## What does registration mean?

While connected to shared Wi-Fi, PIKU periodically sends a small form to Node V1 at:

```text
POST /api/peers/register
```

The form tells Node V1 which robot is connecting and what it supports. Node V1 trusts the network source address it observes instead of an address claimed by PIKU.

## What is `PIKU_2_0_1`?

`PIKU_2_0_1` is the robot's stable software identity. It appears in `/ping`, telemetry, registration, and the Node V1 peer list.

## What is `/cps`?

`/cps` is the centralized dashboard served by CPS Node V1. It shows the participating robots and provides telemetry and control from one place.

## How does Node V1 control PIKU?

The Node V1 dashboard calls PIKU's existing local HTTP routes. For example, `/mode` selects MANUAL or AUTO and `/cmd` sends movement or STOP. PIKU still validates and applies every command locally.

## How does AUTO remain local?

AUTO navigation runs in PIKU's `NavigationManager`. PIKU reads its own sensors, scans with its own servo, chooses a local route, and applies its own safety rules. Node V1 does not replace this logic.

## What happens if Node V1 turns off?

Registration attempts fail quietly. PIKU keeps its own SoftAP, dashboard, STA connection, MANUAL mode, AUTO mode, sensors, alarms, and STOP behavior.

## How are STOP and safety preserved?

STOP is accepted in MANUAL and AUTO. It is handled before lower-priority service work. Manual movement also has a 750 ms deadman timeout. Critical local hazards can stop or block motion. Coordinator registration cannot create movement commands or change robot mode.

## What do the main source files do?

- `src/main.cpp`: starts the system and coordinates the main robot loop.
- `MotorController`: owns motor direction outputs.
- `DriveCommandHandler`: checks and applies MANUAL movement requests.
- `NavigationManager`: runs AUTO navigation and obstacle recovery.
- `SensorManager`: reads and schedules the sensors.
- `SafetyManager`: classifies hazards and blocks unsafe motion.
- `ServoScanner`: moves the ultrasonic sensor head.
- `WebDashboard`: serves the dashboard, APIs, SoftAP, STA, and Wi-Fi setup.
- `CoordinatorRegistrar`: finds Node V1 and sends periodic registration.
- `DashboardPublisher`: copies robot state into dashboard telemetry.

## How does this repository relate to the other nodes?

- [CPS Node V1](https://github.com/hhh-habib/CPS-Node-V1-Stage-4-Coordinator-Integration) is the fixed sensing node and coordinator.
- [PIKU V2.0.1 Stage 3](https://github.com/hhh-habib/PIKU-V2.0.1-Stage-3-CPS-Integration) is this ESP32 mobile agent.
- [PIKU 2.1 Rev A Stage 4](https://github.com/hhh-habib/PIKU-2.1-Rev-A-Stage-4-CPS-Integration) is the newer ESP32-S3 mobile agent.

The research lead reported that all three operated together on `realme2pro`. That result is a functional physical observation, not a measured latency or reliability experiment.
