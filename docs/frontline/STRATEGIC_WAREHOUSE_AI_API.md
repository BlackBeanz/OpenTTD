# Strategic warehouse AI API (mainline freight foundation)

Stacked on the adaptive road-network AI. No Project Ares dependency, combat code, new cargo, resource creation, or save schema change.

## Script API
- `AIStation.GetWarehouseFactionID(station)`: -1 for an invalid/inaccessible station; 0 for no active receiver; otherwise the explicit recipient's faction ID, independent of town affiliation.
- `AIStation.WarehouseAcceptsCargo(station, cargo)`: uses the same native acceptance predicate as delivery and the station UI. It does not promise the warehouse will receive the entire load; ordinary accepting industries still take precedence.
- `AIStation.DesignateFactionWarehouse(station)`: an affiliated company can designate its own freight station for its current faction, using the existing offline command. New designations accept all mapped strategic cargo. A same-faction designation is idempotent and preserves its existing resource filter. Other-faction designations, neutral companies, invalid stations, and passenger-only stops are rejected. The existing native ownership and offline command restrictions still apply. No direct stockpile changes.

## Acceptance
1. Switch to this branch, regenerate/build the native API and language packs through the normal CMake Release build, run the full CTest suite.
2. In an offline scenario, assign an AI company to a faction and create an owned truck stop (use a test script). Before designation expect recipient 0 and false for coal acceptance. Invoke DesignateFactionWarehouse, expect true; recipient must equal AICompany.GetFactionID(AICompany.COMPANY_SELF). The station window should show that faction and all mapped resources.
3. Query COAL, OIL_, and GOOD if available; compare WarehouseAcceptsCargo against the station window and native cargo mapping. Passengers and unmapped cargo must return false. Test invalid station/cargo IDs. Normal industry acceptance is not the same as warehouse acceptance.
4. Repeat designation, verify no new station or altered receiver. Using the station UI while controlling the owner, configure a single-resource filter and verify an idempotent designation preserves it; configure a different faction and verify the script refuses to overwrite. Test neutral company, bus-only stop, foreign station and network mode.
5. Deliver coal to the designated station, away from a competing accepting industry. Verify normal income and exact strategic credit; repeat with industry overlap. Save/reload and verify designation remains; change town faction and confirm the explicit receiver remains unchanged.
6. Rerun the adaptive passenger/road-network acceptance and existing political transition tests. The API is additive; existing AI scripts need no change.

## Status and next step
Source integration only: native compilation, generated Squirrel binding, and runtime tests are pending. This does not yet automate freight construction or truck purchase. Next pilot: one cargo source, one owned capital-area warehouse, one truck, bounded road connection, and ordinary delivery orders. Add route lifecycle and resource-need prioritization only after the end-to-end delivery test succeeds.
