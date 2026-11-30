# Robot Companion — Industrial Design Direction V01

**Date:** 2026-11-29  
**Decision level:** reference aesthetics ACCEPTED by product owner; exact geometry, physical fit and implementation remain exploratory.  
**Source:** original 1536×1536 user-uploaded reference image in the 2026-11-29 chat, depicting a warm-white rounded-square head with dark front face, aqua eyes, a centered camera above the face, top surface access outline, small body and two black side track-like rolling modules.

> Image provenance: original is a user-provided visual reference; do not substitute random web images. The exact original bytes are retained as the source chat attachment; this repo currently documents the image but does not claim the binary is committed unless `docs/design/reference-original.webp` exists. SHA-256 should be recorded when the original image asset is added. User-supplied design reference; no claim of model ownership or product manufacturing license.

## Non-negotiable visual language

- Large monolithic head shaped like a **rounded square / soft cube**, strongly rounded corners, subtly convex transitions, off-white matte/satin surface.
- Dominant continuous **near-black face panel**, softly rounded and recessed, minimal visible bezel.
- **Large friendly aqua/ice-blue oval eyes** and minimal mouth, no exaggerated mechanical details.
- **Small centrally aligned camera lens directly above the face**, visually discrete dark circular bezel.
- Upper surface touch area invisible or fine flush seam; no protruding touch buttons.
- Side openings minimal; microphone acoustical port and speaker grille subtle, not blocked by solid shell.
- Mechanisms and wiring hidden. Head tilt/pan joint should seem integrated, not like exposed hobby hardware.
- Base modular and visually subdued. User reference shows **two black lateral track-like modules**. These are visual cues, **not proof that tracks are chosen**: M01 differential-wheel base can use two wheel shrouds that suggest the form, while an actual tracked base is a separate possible future variant.

## Constraints from PURCHASED electronics (not yet received)

| Item | Grounded manufacturer specification | CAD usage |
|---|---|---|
| Waveshare ESP32-P4-NANO-WIFI6-DB Kit A | ESP32-P4 + ESP32-C5, OV5647, microphone, speaker, connectors; actual PCB dimension and ports must be measured/verified | **Placeholder only**; older Module-DEV-KIT STEP cannot justify fit |
| Waveshare 2inch LCD Module IPS SPI SKU 17344 | **58.0 × 35.0 mm** PCB module; **40.8 × 30.6 mm** active area in landscape; ST7789VW | Actual luminous face area limited to 40.8 × 30.6 mm, unless a different display is selected |
| OV5647 RPi Camera (B) | Kit accessory, lens dimension and CSI cable routing need physical verification | Position target centered ABOVE facial opening, not mounting validated |
| 2 × Feetech HD-1910-C001 | Selected and purchased; bus, current and torque margin not bench-tested | Pan and tilt hidden; prior MG90S geometry is not interchangeable |
| 8Ω / 2W speaker | Included with Kit A | Size and acoustic outlet still unverified |

Manufacturer LCD: https://www.waveshare.com/2inch-lcd-module.htm  
Manufacturer new P4 board: https://docs.waveshare.com/ESP32-P4-NANO-WIFI6-DB

**Design reality check:** reference image eyes visually fill a wide facial display, but our bought screen actively emits in only **40.8 × 30.6 mm**. Increasing the black face/bezel to 75–80 mm does **not** increase the illuminated eye size. The CAD must display the true LCD active-area proxy to avoid deceptive mockups. If that does not meet the desired visual proportions in physical tests, revisit display size early rather than pretending a bigger face is a bigger LCD.

## Parametric CAD proposal

`mechanics/cad/industrial_reference_core_mobile_v03.scad` is a **visual volume study**, not a 3D printable enclosure or electronic placement drawing. It preserves old models; generated same-stem PNG, STL, GLB are required.

| Parameter | Preliminary proposal | Status |
|---|---|---|
| Head external width × height × depth | 100 × 88 × 82 mm | **Aesthetic placeholder** |
| Head corner radius | ~18 mm | Aesthetic study |
| Dark face panel width × height | 78 × 50 mm | Appearance; not screen |
| IPS actual emitting area | 40.8 × 30.6 mm | **Manufacturer** |
| LCD PCB envelope | 58 × 35 mm | **Manufacturer, orientation only** |
| Camera | Centered above face | Position target, not mounting verified |
| Core torso | 88 × 55 × 46 mm | Placeholder, Nano board fit not proved |
| Mobile base width × depth × height | 136 × 126 × 45 mm | Placeholder; not measured |
| Finished concept height | ~170 mm | Over original nominal 150 mm; must optimize after hardware fit |
| Passive wheel / 2WD side covers | Cosmetic proxy only | No motor hub, traction or actual tracks |

Different bases (desk powered stand, mobile wheel M01, future track base) must attach to same **structural core interface**, with battery and drive systems exclusively in the base (ADR-001). Initial swap is powered-off, via mechanically retained cradle and separately accessible keyed electrical harness.

## Worklist for next mechanical gate

1. Inspect actual Nano-WIFI6-DB PCB, mounting points, USB/TF/Ethernet and camera FFC routing; import exact vendor STEP if provided. Do not reuse old board STEP.
2. Measure actual 2-inch LCD module edges, mounting-hole locations, connector and screen active-area optical offset; test horizontal orientation on SPI driver.
3. Create integrated 3D volumes: Nano PCB, LCD, lens, speaker, motor neck, cables and min bend radii; verify no collisions, practical internal screws and service access.
4. Confirm whether screen emitting area is sufficient for reference-like eyes at ordinary viewing distance. This is a **high-priority aesthetic risk**.
5. Start with a full-scale cardboard mockup for proportions and access; then test a head material sample with the concealed capacitive electrode and test the real screen behind the dark window.
6. Measure CG, tip stability and servo torque; validate cable cyclic motion and separate protected servo rail.
7. After verified envelope, create shell panels, fasteners, cable strain relief and print-ready CAD at a later revision. Do not mark V03 as production-ready.

## Acceptance of visual prototype
- Viewed at desk distance, shows rounded head, visually unified near-black front, discrete camera, expressive eyes within **real** luminous LCD region, no exposed wiring or servo cases.
- Side/base aesthetic recalls the source without falsely claiming a tracked propulsion system.
- Share a rendered screenshot and scale photo alongside actual purchased hardware before approving final dimensions.
