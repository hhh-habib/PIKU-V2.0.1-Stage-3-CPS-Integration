# PIKU V2.0.1 Advanced Firmware Testing Record

## Scope

This document records the final reported functional prototype testing for the PIKU V2.0.1 Advanced firmware. It is not a certification report and does not claim calibrated sensor performance.

## Physically tested features

- Manual forward, backward, left, right, pivot/spin, and immediate STOP control
- Auto navigation and autonomous obstacle handling
- Servo centering and autonomous LEFT/FRONT/RIGHT scanning
- Manual LEFT, FRONT, and RIGHT ultrasonic inspection
- Agreement between physical inspection direction, dashboard orientation, and radar direction
- Continuous directional obstacle warning at the configured 7 cm threshold
- Physical buzzer and browser/dashboard warning behavior
- Clearing of directional warnings after obstacle removal or direction change
- Recenter-before-driving behavior with the existing 700 ms servo settling interval
- Fresh FRONT ultrasonic validation before a preserved Manual drive command executes
- Flame, MQ-2 gas, IR, temperature, and ultrasonic warning paths
- Critical-hazard motor blocking and alarm priority
- SoftAP dashboard operation
- Home Wi-Fi scanning, provisioning, connection, and dashboard access
- ST7789 TFT telemetry and warning presentation

No reset was observed during the reported final testing.

## Build verification

The isolated publication copy must pass:

```sh
pio run --target clean
pio run
```

Build verification does not upload firmware.

## Limitations

- Testing was performed as functional prototype testing rather than formal validation.
- MQ-2 readings remain raw/filtered ADC values and require application-specific calibration.
- IR range depends on physical potentiometer adjustment and mounting.
- Ultrasonic performance depends on target geometry, servo alignment, and the installed electrical interface.
- The firmware and robot are not certified life-safety or industrial safety equipment.
