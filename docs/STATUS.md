# Project status | 2026-12-05

**Phase:** concept engineering / packaging feasibility, **NOT** assembly-ready.
**Last merged technical milestones:** official Waveshare STEP retrieved and measured (PRs #19/#22), preliminary P6 pin map (#21), SPI ILI9341 driver compiles (#20), Waveshare kit BOM/first power checklist (#23). CAD desk V02 (#24) merged with matching PNG/STL/GLB generated and verified.
**Bench checkpoint:** one native touch electrode on GPIO2 passed a three-touch test through sample plastic with the SPI LCD active. Three zones are planned for the Pato enclosure; enclosure, motors and complete system remain unvalidated. See the [touch bench record](hardware/pato-native-touch-bench.md). Earlier entries below are historical.

## Current baseline
- See the [final purchase baseline](../bom/PROCUREMENT_2026-11-29.md). The domestic orders are paid per owner, with delivery and inspection not verified. The Nano Kit A and 2-inch LCD were already ordered; the two Feetech servos and MPU6050 / I²C multiplexer were already purchased.
- Build a full-scale cardboard mockup before new enclosure CAD. Start at 150 mm: 88 mm head + 18 mm removable spacer + 44 mm base, then try a 35 mm spacer to compare the 167 mm V03 silhouette. These are comparison dimensions, not mounting geometry. Keep the continuous dark face and represent the exact 40.8 × 30.6 mm emitting area, centered camera, USB-C access, battery latch and removable keyed harness.
- On receipt, inspect board/kit identifiers and measure actual geometry. Bring up the Nano and LCD, CSI, audio and connectivity individually on the bench. Test native touch on actual shell material. Measure each Feetech unloaded, then under restrained motion on a separate current-limited supply before sizing battery distribution. Test ToF bare before putting it behind a window; bench-characterize TCRT5000 at installed clearance and floor finishes with motors off before using it for cliff sensing.
- No wheel motors/driver, holder, regulators, connector selection or mechanical integration has been validated. Desktop first; bumper, local stop and cliff tests remain required before mobile operation.

## What was completed (historical checkpoints)
| PR | Content | State | Evidence |
|---|---|---|---|
| [#1](https://github.com/lhcarvalho/robot-companion/pull/1) | Camera OV5647 selection, MIPI cable and risk checklist | Merged | docs/hardware/camera-selection.md |
| [#2](https://github.com/lhcarvalho/robot-companion/pull/2) | Head envelope and LCD/camera proxies | Merged | mechanics/cad/head_layout_v01.scad; HEAD_LAYOUT_V01.md |
| [#3](https://github.com/lhcarvalho/robot-companion/pull/3) | Pan/tilt kinematic volumes and MG90S torque sensitivity | Merged | mechanics/cad/neck_kinematics_v01.scad; NECK_DESIGN_V01.md |
| [#4](https://github.com/lhcarvalho/robot-companion/pull/4) | Desk packaging / motherboard, audio and power reservations | Merged | mechanics/cad/desk_internal_layout_v01.scad; DESK_INTERNAL_LAYOUT_V01.md |

## Reality check
- **Selected != validated != purchased != tested.**
- Head/torso CAD uses provisional dimensions and overlapping proxies; no printable mounting brackets yet.
- **P4 STEP whole-assembly bounds** measured: 88.359 × 57.091 × 20.100 mm. Actual mounting hole coordinates, connector clearance/orientation and physical revision remain unverified. Old 95×70×18 mm V01 proxy is superseded for board volume planning.
- **Camera moving FFC cable through pan/tilt neck** is the top mechanical risk.
- The SPI LCD was active in the single-zone touch bench test. Simultaneous camera + screen + audio and the final display wiring remain unvalidated.
- Servo safe operating torque, head mass and power budget are unknown.
- Procurement and engineering validation are tracked separately. No complete assembly fit or system-level electrical test has been validated.

## Parallel tasks opened
- [#5 — Mechanical STEP + moving-neck fit](https://github.com/lhcarvalho/robot-companion/issues/5)
- [#6 — Electrical pinout + power + BOM](https://github.com/lhcarvalho/robot-companion/issues/6)
- [#7 — ESP-IDF firmware scaffold + smoke tests](https://github.com/lhcarvalho/robot-companion/issues/7)

## Current next action
Make the 1:1 cardboard mockup and, once components arrive, measure the actual Nano, LCD, servos and battery before committing to fit-critical CAD or pin/power assignments. See [ROADMAP](ROADMAP.md) and [TASKS](TASKS.md).

## Handoff recipe for a model with zero chat history
1. Read root [README](../README.md) and [AGENTS.md](../AGENTS.md).
2. Read this file, [PROJECT_BRIEF](PROJECT_BRIEF.md), [DECISIONS](DECISIONS.md), [OPEN_QUESTIONS](OPEN_QUESTIONS.md), [ROADMAP](ROADMAP.md).
3. Read linked hardware/CAD sources. Inspect the actual files; do not infer their content from summaries.
4. Check open issues and PRs before choosing a task; claim a narrow task in an issue and use your own branch.
5. Do not change approved architecture silently. Attach tests/evidence, update this status and open questions in the PR.
6. No hardware fit claim without manufacturer drawings or measured artifact; no working firmware claim without logs.

## Parallel-work integration — 2026-11-20
- **Mechanical PR #9 merged:** `mechanics/MECHANICAL_INTERFACE_AUDIT.md` and `mechanics/check_envelope.py`. Nominal cavity arithmetic validated; manufacturer STEP could not be downloaded/imported here. **Issue #5 remains open.**
- **Electrical PR #10 merged:** `electronics/INTERFACE_MATRIX.md` and `electronics/POWER_BUDGET.csv`. Wiring GPIO pin numbers and load currents explicitly UNKNOWN. **Issue #6 remains open.**
- **Firmware PR #11 merged:** `firmware/` ESP-IDF scaffold for P4, safe-idle loop, `tests/SMOKE_TEST_MATRIX.md`. ESP-IDF unavailable in this execution; **NOT COMPILED / NOT RUN**. **Issue #7 remains open.**

**Next owner actions:** vendor STEP/import and cable routing (A), pinout and protected servo supply (B), then flash/bench test and camera/LCD/audio integration (C). Baseline cross-compilation passed, but does not complete G1/G2/G3.

## Governance update — 2026-11-20
Repository visibility confirmed **public** through GitHub API. **Superseded governance note:** project-owner-authorized agents operating under `lhcarvalho` may review and merge routine PRs after checks. Other accounts may open PRs but should have no write/merge rights. This is a process rule, not proof of enforced branch protection. Firmware motion-safety PR #13 was merged after successful CI; ESP-IDF hardware integration remains untested and issue #7 stays open.

## Verified checkpoint — 2026-11-20 (PRs #15–#17)
- **CAD #15**: GitHub Actions generated and committed 3 PNG + 3 STL + 3 GLB for the V01 models. Preview and file-preservation checks passed. See `mechanics/exports/`, `docs/CAD_ASSET_POLICY.md` and `docs/MECHANICAL_INDEX.md`.
- **Firmware #16**: ESP-IDF v5.5 / esp32p4 cross-compile passed in GitHub Actions [run 44801017376](https://github.com/lhcarvalho/robot-companion/actions/runs/44801017376). No flash or bench test.
- **Mechanical #17**: added head 2D envelope calculation and assembly acceptance plan. No vendor STEP import, moving-cable fatigue test or confirmed 3D fit. Issue #5 remains open.
- **Electrical #6**: exact pin/rail verification and regulated servo power still open; do not wire against provisional assignments.
- **All CAD assets remain exploratory**, not validated printable parts. Next: physical board models, reliable CSI FFC neck design, GPIO/power engineering and actual hardware bring-up.

## November 20, 2026 — STEP, P6, ILI9341 update
- PR [#19](https://github.com/lhcarvalho/robot-companion/pull/19): vendor ZIP retrieved, CRC and SHA-256 verified; includes 29.86 MB STEP plus DXF/PDF. No manufacturer CAD binaries redistributed.
- PR [#22](https://github.com/lhcarvalho/robot-companion/pull/22): OpenCascade/CadQuery import successfully measured overall STEP bounding extents **88.359 × 57.091 × 20.100 mm**. [CI measurement](https://github.com/lhcarvalho/robot-companion/actions/runs/44850219227). These are not PCB-hole or port-mount dimensions and do not prove fit.
- PR [#21](https://github.com/lhcarvalho/robot-companion/pull/21): preliminary 40-pin P6 schematic contacts and provisional SPI/servo signals. Actual physical header orientation and GPIO collision checks remain open.
- PR [#20](https://github.com/lhcarvalho/robot-companion/pull/20): `robot_display` ILI9341 driver compiled with ESP-IDF v5.5 on the P4; **no display was connected**. GPIO pin allocation and BL circuit unverified, driver only initializes on explicit call.
- PR [#23](https://github.com/lhcarvalho/robot-companion/pull/23): BOM now records Waveshare KIT-A bundles camera/FFC and 8Ω 2W speaker, plus pre-power checklist and BOM CI.
- PR [#24](https://github.com/lhcarvalho/robot-companion/pull/24): desk layout V02 uses measured STEP whole-assembly envelope and preserves V01; PNG/STL/GLB generated and PR merged.

**Next technical priorities:** real board mounting holes/connector clearance, verified flex-rated CSI cable in moving neck, P6 physical pin-1 and power loads, then LCD/camera/audio bench tests. Issues #5/#6/#7 remain open. No physical hardware tests recorded.

## Product architecture update — 2026-11-21
**New approved decision:** no main battery in reusable electronics/head core. Each interchangeable base provides its own regulated energy solution; bench stand starts with a cable and current-limited supply. Desktop/mobile bases can differ in battery capacity or chemistry provided their interface is properly regulated and protected. See [ADR-001](adr/ADR-001-modular-base-power.md). Actual mating connector/pinout, current, charger and power-path behavior are **not selected or tested**. CAD V01/V02 remains historical concept only.

## Modular attachment concept — 2026-11-21
Candidate design: structural slide-on rail/cradle + positive latch, accessible manual keyed electrical harness for initial bench/desk prototypes, no hot swapping. Frequent consumer base swapping will require a separately qualified high-cycle blind-mate/other connector. See [concept V01](../mechanics/BASE_COUPLING_CONCEPT_V01.md) and [SVG](diagrams/base-coupling-concept-v01.svg). **No dimensional CAD, source pinout, physical tests, approved connector or batteries.**

## 2026-11-23 — G7 mobile base option M01
Added [differential-drive mobile base design V01](../mechanics/MOBILE_BASE_DIFFERENTIAL_V01.md) and a [top-view schematic](diagrams/mobile-base-differential-v01.svg). **Concept only**: 2 encoded drive motors, passive caster, protected battery, base-local motor driver and failsafe controller, obstacle/bumper and cliff safety. No wheel, motor, controller, battery, geometry or current validated; no autonomous indoor driving. Alternative interchangeable bases remain possible.

## Purchase and hardware rebaseline — 2026-11-24
Owner showed AliExpress order **awaiting delivery** for Waveshare **ESP32-P4-NANO-WIFI6-DB Kit A** (R$213.73 item) and **2-inch IPS SPI LCD** (R$74.79 item). Order subtotal **R$288.52**, charged order total **R$394.04**; remaining R$105.52 not itemized in screenshot (tax/shipping/other adjustments unspecified). Kit A pictured with OV5647 camera, matching camera ribbons, antenna and 8-ohm 2W speaker: bundled but **not independently received**. BOM updated to ordered-not-received. **No physical tests**. Critical migration: prior CAD/STEP measures the different P4-Module-DEV-KIT; prior ILI9341 driver builds for old screen, not proof of new LCD; prior C6 integration needs revisit for Nano-WIFI6-DB's C5. Confirm physical board model/part numbers and read official schematics on arrival before wiring. Previous status paragraphs describe historical scope.

## 2026-11-29 — industrial aesthetic V01 and CAD V03
Owner provided an actual 1536×1536 visual reference (original source attachment in conversation). [Design spec](design/INDUSTRIAL_DESIGN_V01.md) adopts large warm-white soft head, near-black face, aqua eyes, centered camera, top touch and compact mobile base with track-like cosmetic shrouds; true propulsion architecture stays open, M01 remains differential-wheel candidate. [CAD V03](../mechanics/cad/industrial_reference_core_mobile_v03.scad) is a **nonprintable visual geometry proxy**. Purchased 2-inch IPS LCD has **40.8×30.6 mm** active viewing area vs 58×35 mm whole module; a larger dark front window does not enlarge luminous eyes. The user reference source image is in the chat attachment; binary not yet claimed to exist in repo. No hardware fit, electrical validation or real head motion.

## 2026-12-05 — WonderDuck visual reference
[V04 visual packaging study](design/INDUSTRIAL_DESIGN_V02_WONDERDUCK.md): rounded head, central front camera, two-axis movement, and separate removable desk/mobile bases. The differential base remains two-wheel drive with passive support; physical bring-up remains bench-first. No change to purchased components, electronics, safety gates, or firmware. Validate camera/LCD packaging and moving cable on actual hardware before fabricating the head.

## 2026-12-05 — seleção da cabeça B / Pato

A [V05](design/INDUSTRIAL_DESIGN_V03_PATO.md) incorpora o topo orgânico, as bochechas e o bico curto fixo selecionados pelo proprietário. A base de duas rodas segue removível. A geometria externa foi estudada; encaixes, Feetech reais e cabo CSI seguem pendentes de validação física.

## 2026-12-05 — checkpoint de bancada da Nano

[Sketches Arduino e evidências](../firmware/bench/pato-nano/README.md) atualmente versionados. A Nano e o LCD Waveshare 2″ SPI renderizaram os olhos em bancada, a piscada V3 foi aprovada e a câmera OV5647 capturou quadros em testes separados. As três zonas da carcaça continuam planejadas; uma zona GPIO2 detectou aproximação e carinho. A última versão gravada mediu 20 ms entre quadros ativos das olhadinhas; aprovação visual dessa versão e teste de câmera em luz natural ainda pendentes. A proposta de chicote com trava da tela não altera a montagem de bancada e não foi fabricada.
