# System architecture — conceptual v1

## Logical domains
1. **Hardware P4** (ESP-IDF): CSI camera, 2-inch SPI IPS LCD (controller to verify), audio I/O, microcontroller peripherals; protected servo actuation, local behavior/state and watchdogs.
2. **Connectivity C5** (on the purchased Waveshare Nano board): Wi-Fi 6/BLE communications to optional home backend. P4 remains locally functional in disconnected mode.
3. **Reusable core**: P4 mounted fixed in the electronics torso (provisional), OV5647 and LCD in moving head, 2-axis Feetech HD-1910-C001 TTL bus servos and speaker; **no main battery**. An interchangeable base provides regulated power (or external cable during prototyping). The head and electronics are shared; batteries and locomotion live in the bases.
4. **Optional home AI server**: Python gateway, PC RTX 3080 to handle richer ASR, LLM and vision; cloud API optional. Never on movement safety critical path.
5. **Interchangeable bases**: bench stand with regulated supply; desktop power/battery base; future mobile base with battery, differential-drive motor driver, encoders, bumper, front ToF and cliff sensing. LiDAR/SLAM only later.

## High-level data flows
```mermaid
flowchart TB
  Camera[OV5647 CSI camera] --> P4[ESP32-P4 / ESP-IDF]
  P4 --> LCD[2-inch SPI IPS LCD]
  Audio[Microphone and speaker] <--> P4
  Sensors[Safety sensors] --> Safety[Deterministic safety controller]
  Safety --> Motion[Servo / later wheel motor drivers]
  P4 --> Safety
  Touch[Native P4 capacitive electrode] --> P4
  P4 <--> C5[ESP32-C5 wireless link]
  C5 <--> Server[Optional local RTX 3080 / remote AI]
```

## Decisions / constraints
- No autonomous high-level model issues arbitrary motor PWM; permitted actions are sanitized by local controller.
- On link drop, motion commands time out to stop. Low-voltage faults also stop movement.
- Local vision model support must be tested on chosen P4 firmware, not assumed.
- Webcam-like stream and speech can be sent to external AI only under explicit configuration/privacy controls.
- Design modular capabilities: `face.detect`, `face.identify`, `display.expression`, `head.pan_tilt`, `motion.drive` (mobile only), `safety.stop`.

## Interface notes
- P4 has CSI and SPI peripherals, but **full GPIO map has not been verified** against Waveshare board schematics. An earlier hypothetical pinmap was discussed; it is **not approved wiring**.
- Camera cable through neck is an unsolved mechanical/electrical integration risk.
- Servos use a separate protected supply, not the MCU 3.3 V rail. Reference grounds and serial-bus levels must be checked; see [ADR-002](adr/ADR-002-prototype-power-and-native-touch.md).
- Internal placement: fixed P4 in torso, moving LCD/OV5647 in head is a preferred **candidate** that may change due to cable reliability.
- No final API schema or message protocol established yet. A future issue must specify compatibility/versioning.

## Diagram
See [system architecture SVG](diagrams/system-architecture.svg) and [mechanical concept SVG](diagrams/mechanical-envelope.svg). Diagrams are conceptual, not validated engineering drawings.

## Accepted modular power decision (2026-11-21)
See [ADR-001: battery in interchangeable bases](adr/ADR-001-modular-base-power.md) and [base/core interface requirements](../electronics/BASE_INTERFACE_V01.md). Initial base switching is **power-off only**; charging during operation requires a verified power-path circuit. Mechanical interface, connector, supply/current ratings and safe base identification remain unresolved. Earlier shell illustrations that placed a battery/regulator in the shared core are historical placeholders, not binding decisions.
