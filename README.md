# Robot Companion

**Status:** engineering concept / first CAD packaging studies. **Not yet built or physically validated.**

A modular hobby **AI companion robot** designed for a desk and, later, a detachable wheeled base for supervised interaction at home. Friendly, expressive rounded-square face, 2-axis head, compact local vision, and optional higher-quality speech/intelligence via an RTX 3080 PC or cloud API. The robot must retain basic sensing/reactions and movement safety offline.

## Read this first

| Document | Purpose |
|---|---|
| [Product brief](docs/PROJECT_BRIEF.md) | Objective, user experience, product constraints and MVP success |
| [Project history](docs/HISTORY.md) | Chronology, completed PRs, what has NOT been done |
| [Current status / resume guide](docs/STATUS.md) | **Where we are, what is real and next action** |
| [Roadmap](docs/ROADMAP.md) | Gated milestones and priorities |
| [Decision register](docs/DECISIONS.md) | Selected vs provisional vs unresolved choices |
| [Open questions and risks](docs/OPEN_QUESTIONS.md) | Blockers and required evidence |
| [System architecture](docs/ARCHITECTURE.md) | Hardware/software boundaries and interactions |
| [BOM](bom/BOM.csv) · [Purchase baseline](bom/PROCUREMENT_2026-11-29.md) | Selected and bought parts; bench quantities and items still open |
| [CAD / drawings index](docs/MECHANICAL_INDEX.md) | Models and diagrams with maturity notes |
| [Tasks / agent lanes](docs/TASKS.md) | Parallel work packages and ownership |
| [Agent onboarding](AGENTS.md) / [Contribution guide](CONTRIBUTING.md) | How AI agents and people contribute without conflicts |

## At a glance
- **Compute:** Waveshare ESP32-P4-NANO-WIFI6-DB Kit A with ESP32-C5 connectivity; the kit includes an OV5647 camera, cables and speaker, pending receipt inspection.
- **Face:** Waveshare 2-inch IPS SPI LCD, OV5647 above the continuous dark face, and a concealed electrode for native P4 touch.
- **Form:** warm-white rounded-square head; make a full-scale cardboard model around the 150 mm target before enclosure fabrication.
- **Actuation:** pan/tilt neck with 2 × Feetech HD-1910-C001 TTL bus servos; brackets, cable travel and peak load still unverified.
- **Modes:** desk/bench first. SmallRig 4331 USB-C rechargeable battery in the removable base only; charge with the robot off. Two-wheel mobile base is a separate concept with local safety.
- **Local/offline:** expressions and appropriate lightweight AI perception when validated. **No realistic ChatGPT-level offline conversation on P4 alone.**

## Current build maturity
Existing OpenSCAD revisions are **volume and appearance studies**, not fabrication files. Nano fit, cable clearance, pin allocation, protected power, hardware tests and final geometry are outstanding. Read [STATUS](docs/STATUS.md).

## Project diagrams
[System architecture](docs/diagrams/system-architecture.svg) · [Mechanical envelope](docs/diagrams/mechanical-envelope.svg).

## For a new model arriving with zero context
Open [AGENTS.md](AGENTS.md), follow its reading order, and consult GitHub Issues/PRs before selecting a work package. **Do not rely on earlier conversations.** The repository should always contain enough validated context to resume work.

## Working method
ChatGPT for research, product decisions and technical review; Codex/agents for scoped implementation, tests and CAD. Branch -> PR -> verified merge. Source files and evidentiary logs live here, not solely in chat.
