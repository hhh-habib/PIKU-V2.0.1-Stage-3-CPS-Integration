# PIKU V2.0.1 Stage 3 — CPS Physical Validation

## Result

**PIKU V2.0.1 Stage 3 — Physical Validation: PASS (research-lead reported)**

- Report date: 11 September 2026
- Firmware role: PIKU V2.0.1 Stage 3 CPS Integration
- Stable identity: `PIKU_2_0_1`
- Shared network used for the three-node test: `realme2pro`
- Evidence category: reported physical functional observation

The research lead supplied the results below as the authorization basis for final freeze and private publication. This document preserves that evidence category: it does not convert the observations into independently reproduced measurements.

## A. Standalone validation — PASS

Reported observations:

- PIKU booted and operated independently.
- Its own SoftAP and dashboard remained available.
- STA access operated.
- MANUAL control operated.
- AUTO operation remained local.
- STOP operated.
- Existing sensing, autonomy, and safety behavior remained usable in the performed test.

Node V1 was not required for standalone operation.

## B. CPS Node V1 two-node integration — PASS

Reported observations:

- PIKU V2.0.1 and CPS Node V1 joined the same local Wi-Fi architecture.
- PIKU registered as `PIKU_2_0_1`.
- PIKU appeared ONLINE in Node V1 `/cps`.
- PIKU telemetry was available through the coordinator.
- PIKU accepted coordinator control.
- MANUAL, AUTO, and STOP remained locally enforced.
- PIKU continued to retain its own SoftAP and direct access path.

## C. realme2pro DHCP and registration — PASS

Reported observations:

- PIKU connected successfully to `realme2pro` using DHCP.
- Node V1 and PIKU were simultaneously reachable on the shared hotspot.
- Dynamic peer registration allowed Node V1 to learn PIKU's current private address.
- PIKU telemetry and control were available through `/cps`.
- Shared-Wi-Fi operation was qualitatively responsive.

No numerical latency samples, distribution, jitter, or packet-loss measurements were collected.

## FULL THREE-NODE CPS INTEGRATION — PHYSICAL PASS

Tested architecture (research-lead reported):

```text
realme2pro
|-- CPS Node V1
|-- PIKU V2.0.1
|-- PIKU 2.1 Rev A
`-- operator phone/laptop
    `-- Node V1 /cps dashboard
```

Reported observations:

- All three nodes connected to the shared `realme2pro` network.
- PIKU V2.0.1 was ONLINE.
- PIKU 2.1 Rev A was ONLINE.
- Registration was successful.
- Node V1 `/cps` displayed both robots.
- PIKU V2.0.1 telemetry was available.
- PIKU 2.1 Rev A telemetry was available.
- Both robots were controlled successfully through `/cps`.
- MANUAL was tested successfully.
- AUTO was tested successfully while remaining locally executed on each robot.
- STOP was tested successfully while remaining locally enforced.
- PIKU V2.0.1's own SoftAP remained usable.
- PIKU V2.0.1's own STA path remained usable.
- PIKU 2.1 Rev A's standalone access and operation paths remained usable.
- No abnormal crash or reboot was observed during the reported integration session.
- Responsiveness was observed as very good qualitatively.

The responsiveness statement is a qualitative observation only. No instrumented control-latency samples, latency distribution, jitter, packet-loss series, or formal response-time bound was measured in this session.

## Preserved architecture

Node V1 adds peer discovery, visibility, telemetry aggregation, and centralized operator control. It does not replace either robot's local autonomous navigation or safety behavior. Coordinator loss therefore does not intentionally stop standalone robot operation.

## Scientific boundary

The reported tests support a functional prototype integration result. They do not establish:

- A measured control-latency distribution
- Formal RF range, packet-loss, or reliability performance
- Calibrated MQ-2 gas concentration in ppm
- Calibrated ultrasonic accuracy
- Industrial or life-safety certification
- An alternate-radio subsystem or automatic wireless failover
- SLAM, odometry, mapping, or global localization
- Long-duration reliability or multi-trial statistical confidence

MQ-2 behavior remains qualitative gas/smoke/combustible-risk sensing. IR proximity depends on material, geometry, and environmental conditions. Ultrasonic sensing remains short-range obstacle/range sensing for the prototype.

## Freeze decision

On the basis of the reported physical PASS and successful repository build/static regression checks, the research lead authorized this firmware for final private Git freeze and publication. Later performance or scientific claims require their own instrumented protocols and evidence.
