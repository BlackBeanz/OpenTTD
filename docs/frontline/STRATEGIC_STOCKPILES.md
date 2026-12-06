# Strategic stockpiles (v0.0.7, first slice)

Each non-neutral faction has seven strategic resource balances: food, fuel, steel, coal, construction materials, industrial supplies and equipment. These are abstract inventory units, not yet cargo tonnes, money or production output. Resource slots are stable and must not be reordered. Each balance is an unsigned integer from zero through 1,000,000,000. New factions and older saves start with zero balances.

## Scenario editor
Open Town Directory, select a non-neutral faction, then open the resource dropdown to see all seven balances. Select a resource and click Set reserve to enter its starting quantity (digits only, no separators). In normal gameplay the balances remain viewable but editing is disabled. Neutral has no stockpile. Faction deletion requires no affiliated towns and zero balances; clear reserves explicitly before deletion.

## Accounting and persistence
The header-only accounting layer provides bounded set, credit and debit operations; failed transactions do not change balances. Faction records are authoritative, not copied into towns. The FCTN table gains a seven-element U32 array at fork save version 373. Loading invalid balances rejects the save. Older saves preserve political attributes but initialize zero reserves. Game/catalog reset and faction deletion/recreation do not leak reserves. Back up earlier scenarios before saving.

## Acceptance tests
1. Build Release, regenerate language packs, run CTest (three new cases; expected 113 if prior total 110).
2. Create/select a faction in Scenario Editor, set different amounts for each resource and switch factions to verify isolation. Test zero, one billion, and rejected out-of-range quantities.
3. Confirm neutral and All factions have no editable reserves. Verify a faction with reserves cannot be deleted even if it has no towns; clear reserves and verify deletion/recreation resets balances.
4. Save/reopen a scenario with nonzero balances and load a normal game from it; save/reload again. Confirm balances persist and normal play is read-only. Load a prior v372 backup and verify old political state plus zero reserves.
5. Start a new scenario, confirm reserves reset; test existing territory map and town management.
6. Report build, CTest count and manual results before merging.

## Deferred
Cargo mapping (including NewGRF cargo labels), delivery credits, resource production and consumption, storage capacity gameplay, economic balancing, separate resource dashboard and regional inventories. No automatic income, demand or consumption is implemented in this slice.
