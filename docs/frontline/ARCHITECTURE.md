# Architecture

## Baseline
Fork baseline: 69300e472689f79861aeb50a5007dc1287b047dc.
Relevant files inspected: src/company_base.h, src/town.h, src/industry.h, src/cargotype.h, src/economy.cpp, src/timer/timer_game_economy.h, src/saveload/saveload.h, src/CMakeLists.txt. This is a preliminary review, not a full audit or a verified build.

## Decisions
- Native C++ owns authoritative strategic state. NewGRF supplies compatible cargo/industry/vehicle content; GameScript handles prototype goals and scenarios where supported.
- Faction IDs are independent of CompanyID and tile owners. A neutral affiliation is explicit. Initially associate one company per faction; never equate bankruptcy with political collapse.
- Town affiliation uses stable IDs, never raw pointers in persistent state. Validate IDs on creation, removal and load. Prefer separate strategic storage initially; assess integration with Town during implementation.
- Derive territorial display from town affiliations. Keep ownership and construction permission changes out of first slice.
- Stockpiles are separate from in-transit cargo. Account final accepted deliveries once; transfers and reloads must not duplicate stock. Define capacities, overflow, consumption, and accounting tests before changing payments.
- Use simulation/economy time, deterministic iteration, integer calculations where practical. No wall-clock decisions. Keep game commands validated and read-only UI separate from state mutation.
- Extend save/load with versioned data and explicit defaults for legacy saves. Derived caches are rebuilt, not persisted.
- Gate strategic behavior behind explicit mode; ordinary transport gameplay should remain unaffected.
- Preserve upstream files and licensing; isolate strategic code in src/strategy/ when appropriate, register it using established CMake conventions.

## First slice
Minimal faction identifier, neutral state, affiliation mapping, and unit tests. Then integrate town lifecycle, persistence, and a read-only display in separate changes. Do not start territory transfer or resource consumption before the model and baseline compile.

## Testing
Unit tests for invalid IDs, neutral defaults, lifecycle and deterministic iteration; scenario regression for town deletion and save/load; test ordinary mode. Multiplayer remains out of scope but avoid introducing nondeterminism.
