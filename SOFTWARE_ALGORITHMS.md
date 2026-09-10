# PIKU V2.0.1 Stage 3 — Software Algorithms

This document explains the algorithms implemented in the Stage 3 firmware. It describes rule- and state-based behavior verified against the repository source; it does not claim SLAM, odometry, localization, learned planning, or other future capabilities.

## A. What PIKU V2.0.1 Stage 3 is

PIKU V2.0.1 Stage 3 is an ESP32-based mobile environmental inspection robot and autonomous mobile cyber-physical-system (CPS) agent. It senses its local environment, evaluates hazards, drives in MANUAL or AUTO mode, and publishes status through its own browser dashboard.

The robot can operate standalone through its SoftAP. When a shared Wi-Fi station (STA) connection is available, it can also register with CPS Node V1 and appear in Node V1's centralized `/cps` dashboard. Node V1 is an optional coordinator, not a boot or control-loop dependency: local sensing, safety, motor control, MANUAL operation, AUTO navigation, STOP, alarms, and the direct dashboard remain on PIKU.

## B. Overall software flow

```text
Environment
    ↓
Sensors
    ↓
Safety / State Evaluation
    ↓
Mode Decision
 ┌──────────────┐
 ↓              ↓
MANUAL         AUTO
 ↓              ↓
Command     Navigation
 └──────┬───────┘
        ↓
 Motor Control
        ↓
 Robot Action
        ↓
Telemetry / Dashboard
        ↓
Optional CPS Node V1 Registration
        ↺
```

`src/main.cpp` coordinates this cycle. `SensorManager` updates a shared sensor snapshot, `SafetyManager` classifies that snapshot, the selected control mode decides which motion path may run, and `DashboardPublisher` exposes the resulting state. Networking is serviced during normal loops and cooperative AUTO waits so that STOP and mode changes remain observable.

## C. Algorithm 1 — Boot / initialization

At ESP32 startup, the firmware:

1. Starts serial diagnostics and configures the motor-control GPIOs.
2. Initializes the buzzer, sensors, safety state, and TFT display.
3. Commands a motor STOP before enabling normal operation.
4. Initializes dashboard state as `MANUAL`, `PIVOT`, motor `STOP`, and safety `SAFE`.
5. Centers the ultrasonic servo head, waits for it to settle while continuing service work, and detaches it.
6. Starts PIKU's web server and SoftAP. If a validated STA profile exists, it also starts STA association; otherwise it remains AP-only.
7. Starts the optional coordinator-registration worker and enters the main control loop.

The initial movement state is therefore a deliberate safe STOP. Node V1 does not need to exist or answer during boot.

## D. Algorithm 2 — Manual control

The local dashboard or an allowed local coordinator origin submits `FORWARD`, `BACKWARD`, `LEFT`, `RIGHT`, or `STOP`. Directional commands are accepted only while the control mode is `MANUAL`; STOP is accepted in either mode.

For a MANUAL command, the firmware:

1. Validates the command and, when supplied, its increasing browser sequence number.
2. Gives STOP fail-safe priority; a newer STOP also makes an older in-flight direction command stale.
3. Stops on a stale MANUAL command. The dashboard refreshes held movement every 250 ms, and the firmware deadman stops motion after 750 ms without a fresh command.
4. Applies critical-hazard and forward-obstacle checks before movement.
5. Recenters the sensor head and obtains front-facing evidence before resuming a directional drive request if the operator had moved the head for inspection.
6. Passes an allowed command to `DriveCommandHandler`, which selects forward, backward, pivot turn, spin turn, or STOP through `MotorController`.
7. Publishes the resulting motor and navigation state.

Repeated identical non-STOP commands do not reapply the same motor state. MANUAL forward motion is checked repeatedly against fresh ultrasonic and near-obstacle evidence; backward and turning commands still remain subject to critical safety stops.

## E. Algorithm 3 — Autonomous navigation

AUTO behavior is a local state machine in `NavigationManager`:

1. Check for an operator STOP, a mode change, or a critical safety state.
2. Stop, center the servo, and acquire a fresh front ultrasonic sample.
3. If a near-obstacle condition is active, run the near-obstacle recovery sequence.
4. If a front obstacle is at or inside the configured AUTO threshold, reverse briefly, then scan left, front, and right.
5. Compare valid clearances. Keep the center path if it is clear and at least as open as the sides; otherwise turn toward the clearer valid side.
6. If the path is clear, move forward in short steps while refreshing front measurements and servicing STOP, mode, safety, dashboard, and telemetry work.
7. Stop after the step, settle, and repeat the evaluation.

Near-obstacle recovery stops, warns, waits, reverses briefly, scans left and right, turns toward the clearer side, and then re-evaluates. Invalid scans lead to a stopped/hold state. This is deterministic rule/state-based obstacle avoidance. The firmware does not implement mapping, SLAM, odometry, localization, encoder feedback, or learned planning.

## F. Algorithm 4 — Sensor / hazard processing

`SensorManager` maintains one current `SensorSnapshot` and schedules sensors at rates appropriate to the prototype:

- **Ultrasonic (HC-SR04):** non-blocking trigger/echo timing provides short-range obstacle and scan distance evidence. The snapshot distinguishes a valid distance, no useful echo, and detected sensor-fault evidence.
- **IR obstacle input:** a digital reflective proximity indication contributes near-obstacle evidence. Its response depends on surface reflectivity, geometry, lighting, and sensor adjustment.
- **MQ-2:** raw ADC samples are averaged over a short rolling window, ignored for hazard classification during warm-up, and classified with debounced raw thresholds. These are qualitative/relative gas, smoke, or combustible-risk indications unless the installed sensor is calibrated; the firmware does not report calibrated ppm.
- **Flame input:** a debounced digital indication contributes a critical flame state.
- **DHT22:** temperature and humidity are sampled at a slower interval. Temperature contributes warning and critical classifications; humidity is status telemetry. A failed DHT read retains the last valid value, so the present firmware does not provide a complete freshness guarantee.

These sensors support supervised prototype status and safety decisions. PIKU is not certified industrial, fire, gas, or life-safety equipment.

## G. Algorithm 5 — Safety layer

Movement is not blindly applied. `SafetyManager` debounces and classifies sensor evidence as `SAFE`, `CAUTION`, or `CRITICAL`, while the control paths enforce the relevant gates.

- Debounced high gas-risk, flame, or critical temperature states stop the motors and block all motion.
- Near-obstacle evidence from front ultrasonic or IR can stop forward movement and cause AUTO recovery.
- Ultrasonic obstacle evidence guards MANUAL forward movement and triggers AUTO avoidance.
- STOP is accepted in MANUAL and AUTO and is applied before lower-priority sensor, display, and telemetry work after an HTTP command is received.
- Mode changes interrupt AUTO actions.
- MANUAL and AUTO both continue to run local safety checks; coordinator commands do not bypass them.
- Alarm muting changes sound output only and does not clear the underlying safety state.

## H. Algorithm 6 — Dashboard / telemetry

`WebDashboard` serves PIKU's embedded browser dashboard and HTTP API directly from the ESP32. `DashboardPublisher` copies sensor and control state into telemetry and updates the TFT through `DisplayManager`.

Published state includes sensor values and validity, servo orientation, MANUAL/AUTO mode, turn mode, motor movement, navigation decision, safety state, alarm reason, buzzer state, SoftAP/STA status, address, and signal information. Important routes include `/data`, `/ping`, `/mode`, and `/cmd`.

Because the web server runs on PIKU, a phone or laptop connected directly to the SoftAP can inspect and control the robot without Node V1 or a cloud service.

## I. Algorithm 7 — Wi-Fi / SoftAP / STA logic

PIKU always starts its SoftAP and direct dashboard at:

```text
http://192.168.4.1/
```

STA addressing depends on the selected network:

- Legacy `IUB-IRCPS`: CPS Node V1 is `192.168.10.1` and PIKU V2.0.1 uses static `192.168.10.21`.
- `realme2pro` or any other provisioned Wi-Fi: PIKU uses DHCP, so its private STA address may change.

Wi-Fi provisioning protects the last-known-good (LKG) profile:

```text
new profile → RAM candidate → stable connection for 3 seconds → validated LKG
                          ↘ failure → restore previous LKG
                                      or AP-only if none exists

Forget → remove validated profile → disconnect STA → AP-only
```

A candidate is not written as the validated profile until stability is confirmed. A failed candidate leaves the previous LKG available for rollback. With no valid profile, the firmware stays AP-only and does not repeatedly churn through STA reconnect attempts.

## J. Algorithm 8 — Node V1 registration

PIKU's stable identity is `PIKU_2_0_1`. While STA is connected, `CoordinatorRegistrar` periodically attempts:

```text
POST /api/peers/register
Content-Type: application/x-www-form-urlencoded
```

The registration contains the node identity, schema version, capabilities, and uptime. It intentionally does not claim a peer IP address: Node V1 treats the TCP source IP as authoritative, which lets registration update the coordinator after a DHCP address change.

On legacy `IUB-IRCPS`, PIKU tries Node V1 at `192.168.10.1`. On other networks it can use a configured private IPv4 fallback or bounded best-effort `node-v1.local` discovery. Registration runs periodically in an optional low-priority core-0 task with bounded network waits. Failure is non-blocking and does not reconnect Wi-Fi, change mode, create motion, or make Node V1 a boot dependency.

## K. Algorithm 9 — Dynamic CORS / direct control

Node V1's `/cps` page must call PIKU's HTTP endpoints across the shared private Wi-Fi network. The firmware therefore uses an exact-origin allowlist rather than wildcard control CORS.

Trusted coordinator origins are:

- `http://192.168.10.1` for the legacy coordinator;
- `http://node-v1.local` for mDNS discovery; and
- `http://<active-coordinator-private-IP>` after successful runtime registration.

PIKU also recognizes its own direct local origins, including `http://192.168.4.1`, `http://192.168.10.21`, `http://piku.local`, and its current SoftAP/STA addresses. Same-device or non-browser clients without an `Origin` header retain local compatibility. Unrecognized browser origins receive a rejection. Control remains local/private, no cloud is required, and the standalone dashboard continues to work.

## L. Algorithm 10 — Failure / recovery

The integration is designed to degrade toward standalone operation:

- **Node V1 off:** registration fails quietly; PIKU keeps sensing, safety, MANUAL, AUTO, STOP, SoftAP, STA, and its own dashboard.
- **STA unavailable:** the SoftAP remains available. A validated LKG may be retried at a bounded interval; without one, PIKU remains AP-only.
- **DHCP IP changes:** the next successful registration lets Node V1 learn the current TCP source IP.
- **Bad Wi-Fi candidate:** the candidate is discarded and the previous validated LKG is restored; with no previous LKG, PIKU returns to AP-only mode.
- **Operator STOP or mode change during AUTO:** cooperative waits abort, the motors stop, and the AUTO state records the intervention.
- **Critical local hazard:** the motors stop while the hazard is active. After it clears, AUTO remains latched at STOP until a new mode command explicitly rearms it; MANUAL movement still passes through the normal command and safety gates.

## M. Simplified pseudocode

### Startup

```text
start serial and hardware
initialize buzzer, sensors, safety, and display
STOP motors
set MANUAL + PIVOT + STOP state
center and release sensor servo
start SoftAP and web dashboard
if validated LKG exists: begin STA association
start optional Node V1 registrar
repeat main control loop
```

### MANUAL

```text
service dashboard, sensors, safety, alarms, and telemetry
if STOP pending: stop immediately
if movement heartbeat expired: stop and clear command
if command is not allowed by safety: stop and clear command
if FORWARD lacks safe front clearance: stop and clear command
otherwise apply FORWARD/BACKWARD/LEFT/RIGHT/STOP
publish resulting state
```

### AUTO

```text
if STOP, mode change, or critical hazard: stop and abort
stop and sample FRONT
if near obstacle: reverse, scan sides, turn toward clearer side
else if obstacle within AUTO threshold:
    reverse
    scan LEFT, FRONT, RIGHT
    choose center if clearly best; otherwise turn toward clearer side
else:
    move forward for a short guarded step
stop, settle, and re-evaluate
```

### Wi-Fi candidate / LKG

```text
on new profile:
    keep previous validated LKG
    try new profile as RAM candidate
    if connected continuously for 3 seconds:
        save candidate as validated LKG
    else if candidate fails or times out:
        restore previous LKG if one exists
        otherwise return to AP-only

on Forget:
    erase validated profile
    disconnect STA
    remain AP-only without reconnect churn
```

### Node V1 registration

```text
while registrar task is running:
    if STA connected and registration interval elapsed:
        resolve legacy, configured-private, or mDNS coordinator address
        if address is private:
            POST identity, schema, capabilities, and uptime
            if HTTP 200: remember active coordinator IP for CORS
        continue robot operation regardless of failure
```

## N. Implemented vs planned

### Implemented

- Standalone SoftAP and direct dashboard
- Optional Wi-Fi STA with legacy static addressing and general-network DHCP
- MANUAL driving and all-mode STOP
- Rule/state-based AUTO navigation
- Ultrasonic, IR, MQ-2, flame, temperature, and humidity sensing
- Local safety classification, movement gates, display, and alarms
- Candidate/LKG Wi-Fi validation and rollback
- Periodic Node V1 registration with stable identity
- Exact-origin local CORS for Node V1 `/cps` integration
- Shared-hotspot DHCP operation
- Research-lead-reported physical integration of Node V1, PIKU V2.0.1, and PIKU 2.1 Rev A

### Planned research

- Stronger localization
- Mapping
- Camera and edge AI / TinyML
- Improved sensing and calibration
- Custom PCB development
- Multi-agent mission logic and coordination
- Instrumented communication, latency, RF, and reliability studies
- Raspberry Pi / ROS 2 generation
- SLAM and advanced autonomy

Planned items are future research directions and are not implemented by this firmware.
