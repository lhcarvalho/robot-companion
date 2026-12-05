# AGENTS.md — entrypoint for any new agent

**Read this BEFORE making edits. No chat history is needed.** This repository is the single source of truth for a modular ESP32-P4 companion robot (2026-11-24 purchase: NANO-WIFI6-DB uses ESP32-C5; earlier C6 assets remain historical).

## Mandatory startup order
1. [README.md](README.md)
2. [docs/PROJECT_BRIEF.md](docs/PROJECT_BRIEF.md)
3. [docs/STATUS.md](docs/STATUS.md)
4. [docs/DECISIONS.md](docs/DECISIONS.md)
5. [docs/ROADMAP.md](docs/ROADMAP.md)
6. [docs/OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md)
7. [docs/TASKS.md](docs/TASKS.md) and [CONTRIBUTING.md](CONTRIBUTING.md)
8. **Read actual domain files** under `docs/hardware/`, `mechanics/cad/`, `bom/`; do not assume summaries replace source files.
9. Query open GitHub Issues/PRs and select a non-overlapping task.

## Non-negotiable engineering truth
- Product selection and manufacturer catalog facts are not full electrical/mechanical validation.
- The current OpenSCAD files are **exploratory volume mockups**, not functional parts or print-ready manufacturing files.
- Motherboard `95×70×18` mm, speaker and regulator envelopes are placeholders; don't carry them into purchasing or final manufacturing.
- Camera 15-pin CSI FFC crossing a moving neck is a **critical unsolved risk**.
- Treat LCD SPI GPIO proposals as provisional until cross-checked against the purchased Nano revision and its C5/CSI reservations, then tested.
- Two Feetech HD-1910-C001 bus servos were purchased. The older MG90S PWM concept and its brackets are historical; no validated Feetech wiring, torque margin or fit.
- No physical measurements, fit tests, firmware builds or electronics test logs are in the repo as of 2026-11-20.
- Never invent prices, filenames, sources, compatible pinouts, successful tests, CAD drawings or specific child's biometrics.
- No external LLM/network dependency for motor safety; enforce failsafe locally. Sensitive child-related camera data should be opt-in and stay local by default.

## Execution policy
- If tasked with implementation, make a small scoped branch and PR. **Public repository: project-owner-authorized agents operating through GitHub identity `lhcarvalho` MAY review and merge PRs autonomously after applicable checks and conflict review. Other GitHub users may view, fork, and open PRs but MUST NOT receive merge/write permission. No agent may push directly to `main` or bypass protections.**
- Document specific tests run and failures honestly. If hardware/tools unavailable, state "not tested" and leave validation gate open.
- Update docs where behavior/decisions changed, preferably via coordinator to avoid 3-agent merge conflicts.
- Respect lanes and issue ownership in `docs/TASKS.md`; ask only when a truly new product decision needs owner input.
- Keep source-controlled CAD parametric and explicitly annotate assumed dimensions. Commit original vendor files only with licenses/usage rights verified, otherwise link to them.
- Do not start a mobile SLAM implementation before desk mechanics and electrical safety gates.

## Current task suggestion
Prioritize G1: board STEP + physical connectors, moving camera FFC route, electrical pin map and power. Consult live issues and PRs before choosing the first available item.


## Mandatory CAD versioning and mobile previews
Whenever creating or changing a model in `mechanics/cad/`, **do not overwrite older versions**: use the next sequential `_vNN.scad` filename. Generate and commit `mechanics/exports/<stem>.png`, `<stem>.stl` and `<stem>.glb` for each source revision. Use `python scripts/render_cad_assets.py`, update `docs/MECHANICAL_INDEX.md`, and comply with [CAD_ASSET_POLICY](docs/CAD_ASSET_POLICY.md). The GitHub Actions pipeline auto-generates missing files on agent branches and checks PRs; never merge if required exports are missing. Conceptual STL ≠ validated printable part.

## New architecture constraint — modular power (ADR-001)
The shared head/electronics core contains **no main battery**. Bench prototype uses cable/regulated source; desk and mobile base variants supply their own protected energy. No agent should embed a battery in the shared core, select an unvalidated connector, or treat charging while running/live hot-swapping as approved. Consult [ADR-001](docs/adr/ADR-001-modular-base-power.md) and [interface requirements](electronics/BASE_INTERFACE_V01.md). New geometry revisions must follow immutable CAD+PNG/STL/GLB rules.

## Base attachment concept V01
Read [mechanics/BASE_COUPLING_CONCEPT_V01.md](mechanics/BASE_COUPLING_CONCEPT_V01.md) before designing the interface. Initial concept is slide rails + positive latch + manually accessible keyed plug, *not* pogo/magnets or proven blind-mate. Molex Micro-Fit 3.0 typically has only 30 mating cycles; not a high-cycle base-change interface. No mechanical dimensions, current rating, final wiring or validated printable component are approved. Do not call the explanatory SVG printable CAD. Future _vNN SCAD must preserve old models and include generated PNG/STL/GLB.

## Mobile base concept M01 — NOT final or build-ready (2026-11-23)
Read [mechanics/MOBILE_BASE_DIFFERENTIAL_V01.md](mechanics/MOBILE_BASE_DIFFERENTIAL_V01.md) before mobile-base work. M01 is a candidate *one of several possible interchangeable bases*: 2 encoded geared motors + passive caster, base battery, independent motor watchdog, physical bumper and cliff sensors. Do not order specific motor/driver or approve unsafe tabletop roaming based only on concept dimensions. G7 gates stay open; later CAD requires new versioned SCAD and PNG/STL/GLB.

## New purchase baseline — 2026-11-24
The user showed an AliExpress order awaiting delivery for **Waveshare ESP32-P4-NANO-WIFI6-DB Kit A** (P4+C5, camera, speaker and cables bundled) and **Waveshare 2-inch IPS SPI LCD**, at listed item prices R$213.73 + R$74.79; screenshot overall order total R$394.04 including undisclosed breakdown. Marked **ordered, not received or bench-tested** in BOM. Old P4-Module-DEV-KIT STEP-derived CAD and ILI9341 firmware are **NOT compatible proof**; future mechanical model requires new dimensioned Nano reference, and firmware requires C5 and screen-controller checks. Do not claim GPIO/software support without evidence. Preserve all old CAD exports and code as historical until migration verified.

## Product-owner visual direction — 2026-11-29
Read [docs/design/INDUSTRIAL_DESIGN_V01.md](docs/design/INDUSTRIAL_DESIGN_V01.md). The 2026-11-29 uploaded source image is the **exact reference**, not a web search approximation: white/off-white softly-rounded giant cube head, recessed black screen, aqua eyes, centered camera over face, hidden mechanics and track-like base-side visual forms. Do not confuse track-style wheel shrouds with actual tracked propulsion; M01 is 2WD. Purchased Waveshare 2inch IPS module actual lit area **40.8×30.6 mm** and module **58×35 mm**: BLACK BEZEL CANNOT ENLARGE ACTIVE PIXELS. CAD V03 is visual only; real Nano board form factor/ports/mounts, electromechanical servos and FFC travel remain unvalidated. No proof image binary committed unless file exists in repo.

## Prototype baseline | 2026-11-29
Use the [final purchase baseline](bom/PROCUREMENT_2026-11-29.md) rather than draft shopping quantities. No main battery in the core; SmallRig 4331 charges via its own USB-C with the robot off. Native P4 capacitive touch only (no TTP modules); prototype form and access with cardboard before new enclosure CAD. See [ADR-002](docs/adr/ADR-002-prototype-power-and-native-touch.md) and [status](docs/STATUS.md).

## Registro contínuo no Git (decisão de 2026-12-05)
Versione no repositório cada avanço e decisão do projeto, inclusive o código da Nano gravado nos testes de bancada. Em cada mudança, registre o que foi gravado, o que foi só compilado ou medido, o que foi aprovado na bancada e o que continua em aberto. Preserve versões anteriores e use branch → PR → merge verificado. O repositório é a referência; não deixe evidências técnicas ou código de bancada apenas no chat ou em um computador. Não publique fotos privadas, credenciais ou dados pessoais. Veja o [checkpoint Arduino da Nano](firmware/bench/pato-nano/README.md).
