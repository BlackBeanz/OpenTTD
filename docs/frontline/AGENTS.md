# AI coding guidance for Frontline Logistics

Scope: the strategic extension; follow inherited OpenTTD conventions and any applicable repository instructions.

Read VISION.md, ROADMAP.md, ARCHITECTURE.md, GAME_DESIGN.md and COMPILING.md. Inspect actual source before proposing a change; never invent API names. Prefer the smallest reversible change. Keep simulation separate from UI and transport engine. Do not conflate faction IDs with CompanyID. Maintain deterministic state, validate commands, persist authoritative data with versioned save/load, rebuild caches, and account final cargo deliveries exactly once. Use existing tests and CMake style. Do not claim builds or tests passed unless actually run. Report blockers, assumptions, changed files and exact verification performed. Do not modify master, force-push, merge, or publish releases without explicit approval. Keep real-world military modeling out of this fictional logistics game.
