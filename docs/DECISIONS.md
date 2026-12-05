# Decision register — architecture decision records (ADR-lite)

Status meanings: **DECIDED** product/strategy choice; **CANDIDATE** provisional engineering selection; **OPEN** undecided; **VALIDATED** verified by specified physical/test evidence. Product decisions do not imply engineering validation.

| ID | Status | Decision | Why | Revisit when |
|---|---|---|---|---|
| D-001 | DECIDED | ESP32-P4 as main processor; **ordered Waveshare ESP32-P4-NANO-WIFI6-DB with ESP32-C5** for first prototype | Smaller candidate board and Wi-Fi dual band; purchased 2026-11-24 | Actual C5 link, mechanical/electrical tests pending |
| D-002 | DECIDED | Modular shared head/electronics; removable desk and wheeled bases | Reuse electronics and software | Interface design proves infeasible |
| D-003 | DECIDED | Medium robot; nominal 150 mm, conceptual 120–180 mm | Desk-scale but permits camera/audio/mechanics | Accurate component models prove size insufficient |
| D-004 | DECIDED | Rounded-square head | Room for front expressive display; approachable look | Structural packaging study |
| D-005 | DECIDED | **Ordered Waveshare 2-inch IPS SPI LCD** (240x320; ST7789 controller to verify) instead of 2.4-inch ILI9341 | Smaller panel and IPS aesthetic, purchased 2026-11-24 | Controller, GPIO, fit, optical tests pending |
| D-006 | CANDIDATE | Waveshare RPi Camera (B) OV5647 CSI-2, ideally P4-A kit | Vendor-supported camera/cable pair | Mechanical and on-board validation |
| D-007 | DECIDED | Two Feetech HD-1910-C001 TTL serial-bus servos for head pan/tilt; MG90S is historical | Purchased for the two-axis head | Measure moving mass, torque and current; verify bus interface and mounting before reusing any neck geometry |
| D-008 | DECIDED | P4 in fixed torso, camera and LCD in moving head as initial layout | Reduced servo moving mass | Moving FFC proves unsuitable |
| D-009 | DECIDED | Offline physical safety; RTX 3080/cloud optional for advanced conversations | Reliability and cost | Never relax safety dependency |
| D-010 | OPEN | Exact torso footprint/USB access, speaker SKU, and base coupling electrical/mechanical implementation | Need loads, connector, STEP/measurements | Packaging/electrical proof |
| D-012 | DECIDED | Battery/charging/power source belongs in interchangeable base, not reusable P4 core; bench prototype runs from cable | Reuse same electronics among desk/mobile variants, easy bench testing, lower moving mass | [ADR-001](adr/ADR-001-modular-base-power.md) |
| D-013 | CANDIDATE | First optional mobile base concept: two independent encoded geared drive wheels + passive caster (differential drive); safety controller and battery remain in base | Compact turning, zero-radius pivots, reusable core | [Mobile M01](../mechanics/MOBILE_BASE_DIFFERENTIAL_V01.md); requires sizing and safety tests |
| D-014 | DECIDED | User-uploaded 2026-11-29 visual reference establishes warm-white soft-cube head, dark continuous face, aqua eyes, centered camera and understated modular base | Owner approved precise industrial aesthetic | [Industrial design V01](design/INDUSTRIAL_DESIGN_V01.md); geometry and screen-size fidelity still open |
| D-011 | OPEN | Exact GPIO assignments / backlight PWM / CSI+LCD concurrency | No full pin and electrical conflict matrix yet | Firmware and schematic verification |
| D-015 | DECIDED | Native P4 capacitive touch with concealed copper electrodes; one zone on the bench and three in the Pato enclosure (top and both cheeks); no backup module | Fewer parts and no exposed button | GPIO2 bench-validated; shell and multi-zone validation pending. See [bench record](hardware/pato-native-touch-bench.md) and [ADR-002](adr/ADR-002-prototype-power-and-native-touch.md) |
| D-016 | DECIDED | Removable SmallRig 4331 NP-F550 in the base, via its own USB-C port for charging with the robot off | Detachable base and direct cable charging without a separate charger | Test fit, peak loads and protected distribution; see [ADR-002](adr/ADR-002-prototype-power-and-native-touch.md) |
| D-017 | DECIDED | Full-scale cardboard model first, around 150 mm overall; PCL only for optional small supports | Quick visual and access check without 3D printing | Validate proportions, display size and access before next CAD revision |
| D-018 | DECIDED | No optical odometry in the first mobile base; wheel encoders remain the provisional odometry source | Keep differential-drive scope small | Revisit only if wheel encoder measurements show a need |
| D-019 | DECIDED | Use WonderDuck as a visual reference for a rounded head, high central camera and fixed lower accent; retain detachable base and pan/tilt/2WD plan | Owner direction 2026-12-05 | [Visual V04](design/INDUSTRIAL_DESIGN_V02_WONDERDUCK.md); verify camera, screen and moving cable before fabrication |
| D-020 | DECIDED | Cabeça B / Pato: silhueta orgânica, bochechas largas e bico fixo curto, sem novo atuador | Seleção do proprietário em 2026-12-05 | [CAD V05](design/INDUSTRIAL_DESIGN_V03_PATO.md); validar módulo óptico, servos e acoplamento antes da fabricação |

**Change policy:** For a materially different product/architecture choice add a dated ADR in `docs/adr/`, update this register and cite evidence. Never silently change CAD parameters or claim a candidate is final.
