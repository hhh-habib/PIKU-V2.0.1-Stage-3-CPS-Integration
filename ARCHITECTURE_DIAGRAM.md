# PIKU V2.0.1 Stage 3 — Architecture Diagrams

These diagrams summarize the implemented firmware and the documented CPS platform. Solid current-state nodes are implemented or physically reported as described; future roadmap nodes are explicitly marked planned.

## Diagram A — Internal software architecture

All named firmware components below exist in this repository. `src/main.cpp` is the orchestrator; arrows show primary data or control relationships rather than every function call.

```mermaid
flowchart TD
    ENV[Physical environment] --> SM[SensorManager]
    SM --> SNAP[SensorSnapshot]
    SNAP --> SAFE[SafetyManager]
    SNAP --> NAV[NavigationManager]
    SAFE --> NAV

    MAIN[src/main.cpp] --> SM
    MAIN --> SAFE
    MAIN --> NAV
    MAIN --> DRIVE[DriveCommandHandler]
    MAIN --> BUZZ[BuzzerManager]
    MAIN --> PUB[DashboardPublisher]

    WEB[WebDashboard] -->|mode and command state| MAIN
    NAV --> SCAN[ServoScanner]
    NAV --> MOTOR[MotorController]
    DRIVE --> MOTOR
    SAFE -->|hazard state| BUZZ

    SNAP --> PUB
    SAFE --> PUB
    NAV --> PUB
    MOTOR --> PUB
    PUB --> DISPLAY[DisplayManager]
    PUB -->|telemetry state| WEB

    WIFI[WiFiConfig] --> WEB
    WEB --> REG[CoordinatorRegistrar]
    REG -->|periodic registration| NODE[CPS Node V1]
    NODE -->|trusted local HTTP requests| WEB
```

Source locations include `src/main.cpp` plus matching headers and implementations for `SensorManager`, `SafetyManager`, `NavigationManager`, `MotorController`, `DriveCommandHandler`, `ServoScanner`, `DashboardPublisher`, `WebDashboard`, `WiFiConfig`, `CoordinatorRegistrar`, `DisplayManager`, and `BuzzerManager`.

## Diagram B — MANUAL / AUTO control flow

```mermaid
flowchart TD
    MODE{Selected mode}

    OP[Operator command] --> MAN[MANUAL mode]
    MAN --> VALIDATE[Validate command, sequence, and deadman]
    VALIDATE --> MSAFE{Local safety check}
    MSAFE -->|allowed| MCMD[DriveCommandHandler]
    MSAFE -->|blocked or STOP| MSTOP[Stop motors]
    MCMD --> MOTOR1[Motor command]

    MODE -->|MANUAL| MAN
    MODE -->|AUTO| AUTO[AUTO state machine]
    AUTO --> SENSE[Sense front obstacle]
    SENSE --> DECIDE{Obstacle or near hazard?}
    DECIDE -->|no| STEP[Short guarded forward step]
    DECIDE -->|yes| REVERSE[Stop and reverse]
    REVERSE --> SCAN[Servo scan]
    SCAN --> COMPARE[Compare valid left, front, and right clearance]
    COMPARE --> CHOOSE[Choose safer valid direction]
    CHOOSE --> MOTOR2[Turn or hold]
    STEP --> AGAIN[Stop and re-evaluate]
    MOTOR2 --> AGAIN
    AGAIN --> SENSE

    STOP[STOP, mode change, or critical hazard] --> MSTOP
    STOP --> ASTOP[Abort AUTO and stop motors]
```

Directional web commands are MANUAL-only. STOP remains an all-mode intervention, and both branches remain subject to local safety logic.

## Diagram C — Network architecture

### Standalone

```mermaid
flowchart LR
    CLIENT[Phone or laptop] -->|connect directly| AP[PIKU SoftAP<br/>192.168.4.1]
    AP --> ROBOT[PIKU V2.0.1<br/>dashboard, telemetry, and control]
```

### Integrated local Wi-Fi

```mermaid
flowchart TD
    WIFI[realme2pro or local Wi-Fi]
    WIFI --> NODE[CPS Node V1<br/>coordinator]
    WIFI --> PIKU[PIKU V2.0.1<br/>mobile agent]
    NODE --> CPS[/cps centralized dashboard]
    CPS -->|trusted private HTTP| PIKU
    DIRECT[Phone or laptop] -->|PIKU SoftAP or STA address| PIKU
```

Wi-Fi is the primary shared communication path. PIKU remains directly accessible and independently operational when Node V1 is absent. On legacy `IUB-IRCPS`, Node V1 uses `192.168.10.1` and PIKU uses `192.168.10.21`; on `realme2pro` and other networks, PIKU uses DHCP.

## Diagram D — Full three-node CPS

```mermaid
flowchart TD
    WIFI[realme2pro or local Wi-Fi]
    WIFI --> NODE[CPS Node V1<br/>coordinator and fixed sensing]
    WIFI --> P201[PIKU V2.0.1<br/>mobile agent]
    WIFI --> P21[PIKU 2.1 Rev A<br/>advanced mobile agent]

    BROWSER[Browser on phone or laptop] --> CPS[Node V1 /cps]
    CPS --> NODE
    NODE -->|peer health, endpoints, and telemetry| P201
    NODE -->|peer health, endpoints, and telemetry| P21
```

The research lead reported a physical functional PASS for this three-node architecture on `realme2pro`. That evidence is qualitative functional validation, not an instrumented latency, RF, or reliability measurement. PIKU V2.0.1 has no nRF subsystem; none is shown here.

## Diagram E — Repository relationship

```mermaid
flowchart TD
    ADV[PIKU V2.0.1 Advanced Firmware] --> STAGE3[PIKU V2.0.1 Stage 3 CPS Integration]
    NODE[CPS Node V1 Stage 4<br/>coordinator] --> PLATFORM[3-node IUB-IRCPS platform]
    STAGE3 --> PLATFORM
    P21[PIKU 2.1 Stage 4<br/>advanced mobile agent] --> PLATFORM
```

Related repositories:

- [CPS Node V1 — Stage 4 Coordinator Integration](https://github.com/hhh-habib/CPS-Node-V1-Stage-4-Coordinator-Integration)
- [PIKU 2.1 Rev A — Stage 4 CPS Integration](https://github.com/hhh-habib/PIKU-2.1-Rev-A-Stage-4-CPS-Integration)
- [PIKU V2.0.1 Advanced Firmware](https://github.com/hhh-habib/PIKU-V2.0.1-Advanced-Firmware)

## Diagram F — CPS research roadmap

```mermaid
flowchart TD
    V1[PIKU V1] --> V20[PIKU V2.0]
    V20 --> V201[PIKU V2.0.1]
    V201 --> S3[PIKU V2.0.1 Stage 3 CPS Integration]
    S3 --> INTEGRATION[CPS Node V1 plus PIKU 2.1 integration]
    INTEGRATION --> CURRENT[CURRENT<br/>Research-lead-reported, physically validated<br/>3-node distributed CPS]

    CURRENT --> LOC[PLANNED<br/>localization and mapping]
    LOC --> AI[PLANNED<br/>camera and TinyML]
    AI --> HW[PLANNED<br/>custom PCB and improved sensing]
    HW --> MULTI[PLANNED<br/>multi-agent missions]
    MULTI --> ROS[PLANNED<br/>Raspberry Pi, ROS 2, SLAM,<br/>and advanced autonomy]

    classDef current fill:#d9f2d9,stroke:#267326,color:#000;
    classDef planned fill:#fff3cd,stroke:#9a6b00,color:#000,stroke-dasharray: 5 5;
    class CURRENT current;
    class LOC,AI,HW,MULTI,ROS planned;
```

The current milestone is a functional prototype integration result. Every node marked `PLANNED` is a future research direction, not an implemented capability.
