# Open questions, blockers and risks

Every item should be resolved with **evidence**, an issue/PR link and an updated status. No guessed numbers.

| ID | Priority | Question / missing evidence | Blocking |
|---|---|---|---|
| Q-001 | CRITICAL | What is the purchased Nano PCB revision and its actual outline, connector clearance and mounting pattern? The old Dev Kit STEP is not applicable. | Final torso CAD, purchase |
| Q-002 | CRITICAL | Can OV5647 15-pin CSI FFC and LCD harness safely survive repeated pan/tilt movement? Cable length/radius/strain relief/cycle life? | Moving head |
| Q-003 | HIGH | LCD actual board mounting hole pattern, active-area offsets, connector/backlight load? | Front face printing |
| Q-004 | HIGH | OV5647 lens mechanical center, protrusion, connector orientation and usable field of view? | Camera/window geometry |
| Q-005 | HIGH | Which Nano GPIOs are safe for SPI LCD, native touch and half-duplex Feetech bus when CSI/C5/audio are active? Old P6 notes do not apply as approved wiring. | Schematic/firmware |
| Q-006 | HIGH | What are the 5 V logic and candidate 6 V servo rail peaks, and which regulators/protection survive pack sag and simultaneous starts? | Safe power |
| Q-007 | HIGH | Actual complete moving head mass, CG and torque/tilt margin, desk tip stability? | Final servo/neck selection |
| Q-008 | HIGH | Kit A includes 8Ω/2W speaker; what are the included unit's manufacturer part, dimensions, mate connector and acoustic/microphone route? | Torso enclosure |
| Q-009 | MED | Do the 40.8 × 30.6 mm lit area and dark surround meet the aesthetic goal in the full-scale mockup? | Cosmetic approval |
| Q-010 | MED | Can P4 use CSI capture, SPI animations, audio, Wi-Fi concurrently at useful rate? | Performance acceptance |
| Q-011 | HIGH | What local face recognition flow works robustly in household lighting and protects children's biometric templates? | Offline behavior |
| Q-012 | HIGH | Which keyed connector, mating geometry, rated rails, type-detection and protected power interface will allow switching among external-cable, desk-battery and mobile-battery bases? | Modularity; see ADR-001 |
| Q-013 | MED | What exact materials/print tolerances, screws/inserts, printer/outsourced manufacturing constraints? | Printable production |
| Q-014 | MED | How to route microphone port and accessible mute switch/button? | Audio/privacy |
| Q-015 | HIGH | Can a locking NP-F holder fit SmallRig 4331, clear USB-C and latch access, and carry the required current? | Battery integration |
| Q-016 | MED | One GPIO2 electrode passed through sample plastic. What shell stack, electrode spacing and routing support all three zones without crosstalk while Wi-Fi, LCD and servos are active? [Bench record](hardware/pato-native-touch-bench.md) | Native touch acceptance |
| Q-017 | HIGH | Can the ToF window preserve valid range and the installed cliff sensors distinguish representative floor surfaces from an edge? | Mobile safety |

## Known engineering hazards
- Power servo from protected regulated rail, **never** logic 3.3V; common reference ground, noise management.
- Physical stops and movement safety must work without LLM or network.
- No cyclic cable reliability proof; standard FFC is not automatically flex-rated.
- Never assume GPIO reservation conflicts have been cleared.
- Reject cosmetic mockup as mechanical qualification.
- Mobile version needs cliff/bumper sensors, speed limits and supervised use around children.

## Evidence expectation
Vendor mechanical drawing/STEP, firmware and logs from hardware tests, photographs with actual measuring scale, electrical schematic or calculations. Label all inferred or estimated information. Close each issue only when the specific criterion is met.

## Base power architecture decision (2026-11-21)
Battery location is **decided**: interchangeable base, not the shared core. Connector model, regulated voltage/current, charging/power-path design, power-off swap process and base detection remain open. See [ADR-001](adr/ADR-001-modular-base-power.md) and [interface requirements](../electronics/BASE_INTERFACE_V01.md). The prototype SmallRig 4331 was purchased, but that does not qualify the holder, pack output or power rails. See [ADR-002](adr/ADR-002-prototype-power-and-native-touch.md) before integrating.

## Coupling concept open validation (2026-11-21)
A **slide cradle + mechanical latch + manual unplug harness** is the prototype direction (not electrically or mechanically approved). Remaining: exact rail section/location, strength/print tolerances, insertion/removal access, power rails/current, connector/harness choice (Micro-Fit typically 30 mating cycles, not high-cycle), exposed contact safety, ID/protocol and tip stability. See [mechanics concept](../mechanics/BASE_COUPLING_CONCEPT_V01.md).

## First mobile-base candidate M01 (2026-11-23)
Two independently driven encoder wheels + a passive caster is a **candidate**, not a frozen design. Open: wheel radius/tread, shaft and wheel hubs, gearbox noise/torque/current, H-bridge stall rating, real pack volume, center of mass, tipping, base coupler stiffness, ToF/bumper/cliff blind spots, watchdog independence, floor trials and charging. See [M01 spec](../mechanics/MOBILE_BASE_DIFFERENTIAL_V01.md). G7 remains blocked until physical safety validation.
