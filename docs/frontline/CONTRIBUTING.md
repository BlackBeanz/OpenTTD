# Frontline project contributions

Upstream CONTRIBUTING guidance and licensing remain authoritative for the inherited code. Read COMPILING.md and docs/frontline/ARCHITECTURE.md before modifying C++.

- Keep master stable; base feature branches on development, submit small reviewable PRs.
- Record baseline build/test commands and results. Use existing CMake and test conventions.
- Add regression coverage for ordinary OpenTTD gameplay, save/load and deterministic state where applicable.
- Describe any assumptions, unfinished work, and compatibility changes in the PR.
- Do not reformat unrelated source, update dependencies without reason, or commit generated binaries and credentials.
- Preserve GPLv2 notices; review separate asset/content licenses before distribution.
- Treat names and mechanics as provisional until playtested.
