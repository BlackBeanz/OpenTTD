# Development roadmap

Estimates are provisional for one part-time developer; acceptance gates matter more than dates.

| Milestone | Scope | Acceptance gate |
| --- | --- | --- |
| M0 baseline (weeks 1–2) | Clean build, test, baseline scenario, content experiment | Unmodified fork launches; reproducible build and test instructions |
| M1 factions (weeks 3–6) | Independent faction IDs, town affiliation, UI and persistence | Two factions and neutral affiliation visible; reload preserves state |
| M2 economy (weeks 7–12) | Depot inventory and consumption, cargo recipes and reporting | Final delivery accounted once; transfer does not create inventory; stock never negative |
| M3 campaign (weeks 13–16) | Abstract front, periodic progress, territorial changes | Deterministic fictional progression; stable ownership transitions |
| M4 vertical slice (weeks 17–20) | Scenario goals, scripted opponent, balance, regression tests | Complete playable scenario, save/reload, ordinary OpenTTD mode regression-tested |
| M5 expansion (months 6–9) | AI, civilian economy depth, content and UI | Playtesting validates additional complexity |
| M6 alpha (months 10–12+) | Performance, packaging, licensed art, multiplayer readiness | Published build with corresponding source, reproducible tests and known issues |

## First sprint
1. Verify build requirements in COMPILING.md; record OS/compiler/CMake versions.
2. Build baseline and run existing tests; record command and result.
3. Create a deterministic test scenario with two fictional factions.
4. Trace town lifecycle, company ownership, save/load descriptors and command validation.
5. Add a small tested faction model with no changes to transport behavior.
6. Review and integrate through a pull request.

## Scope rules
No engine rewrite, no tile ownership conversion, no new pathfinder, no tactical units, no multiplayer feature promises until the vertical slice is validated.
