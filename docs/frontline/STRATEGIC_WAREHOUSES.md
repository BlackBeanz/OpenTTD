# Strategic warehouses (v0.0.8.1 prototype)

This first slice designates an existing freight station as a strategic warehouse. No new industry, building sprite, neutral facility or construction tool is introduced. The transport company's station ownership remains unchanged; the receiving faction is independent of it.

## Use
In offline normal play, build a company-owned truck station, rail station, dock or airport. Open its station window. Select a faction from the warehouse dropdown, then choose all strategic resources or a single resource. The station's normal Accepts panel should include mapped cargoes even when there is no accepting industry or house nearby. Select No strategic warehouse to remove designation. Existing editor freight stations may also be designated, subject to the engine's construction rules; ordinary station construction in gameplay is the primary test path.

Deliver coal from a mine to the designated station. Verify accepted units appear in the selected faction's reserves via Town Directory. Do not use the station as a forced transfer or place it in the catchment of a competing receiving industry for this initial smoke test.

## Rules
Only existing mapped cargo labels from CARGO_SUPPLY.md qualify. Passenger-class cargo is excluded. Industry acceptance has first priority; the warehouse receives the remaining matching cargo, otherwise ordinary town acceptance applies. The warehouse does not credit the town or industry twice. Warehouse-only deliveries generate regular transport income and company/station delivery statistics, but no town growth, town cargo-monitor credit or town/industry subsidy bonus. Reserves saturate at the established cap and excess strategic credit is discarded without rejecting cargo. No goods can be withdrawn from the warehouse yet. This is a national ledger receiver, not physical inventory storage.

Offline owner can change designation in normal gameplay; editor can change existing freight stations. Network editing is disabled. Removing the last freight facility clears designation. Factions cannot be deleted while referenced by warehouses. Save version 374 persists recipient and resource selection; old saves initialize no warehouse. Warehouse acceptance is recomputed after loading. No changes to original company ownership.

## Verification
1. Build Release successfully, regenerate language files, run all CTest cases (two added warehouse model tests).
2. Reproduce the original Warningville coal truck experiment WITHOUT a power station. Designate the destination truck station Northern Federation, choose coal, confirm Accepts: Coal, then verify a fully accepted 22-unit load adds 22 units to the faction reserve.
3. Select another faction (including one not affiliated with the closest town), deliver again, check correct reserve isolation.
4. Switch resource to Food and verify warehouse-only coal acceptance disappears. Switch all resources and verify acceptance returns. Disable warehouse and check original station behavior.
5. Test overlap with a power station in catchment: accepted industry share goes to its associated faction, only residual goes to warehouse. Forced transfers do not increase reserves. Unmapped cargo is not newly accepted.
6. Check normal revenue, station/industry statistics, no warehouse-only town growth effect, capacity cap and ordinary cargo delivery regression.
7. Save/reload warehouse designation and balances; load v373 save and verify no warehouse. Remove freight facilities, recreate station and verify designation does not linger. Test faction deletion guard.
8. Confirm normal UI, dropdown, resizing, and each supported station type. Test without modifying other companies' stations.

## Limitations
Single-player prototype, no new graphics, no independent physical warehouse, no construction costs beyond ordinary station construction, no local storage limit, no resource withdrawal, no strategic route graph. The pure model tests do not verify the actual engine integration. Full Windows build, savegame compatibility and live acceptance remain pending. This is a stacked branch based on the unmerged cargo supply PR #14.
