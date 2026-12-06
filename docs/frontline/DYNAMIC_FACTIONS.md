# Dynamic factions (v0.0.4, first slice)

This replaces the fixed gameplay roster with a scenario-owned catalog of up to 64 named non-neutral factions. Neutral (ID 0) is implicit. Town::political_faction remains the sole authority for each town's affiliation. The old registry and prototype helpers are retained for existing tests, not used as a second authoritative map.

## Scenario editor
Open Town Directory from the map menu. New faction creates a named record. Select a faction in the filter to rename it or delete it. Names must be nonempty, at most 48 UTF-8 bytes, without leading/trailing ASCII spaces, ASCII control characters or duplicate exact names. Neutral is reserved. Delete is intentionally restricted to empty factions; reassign their towns first. IDs are bounded and can be reused after deletion; only offline editor commands can modify the catalog. The town assignment dropdown and directory filters now use current catalog records.

## Persistence
Fork save version 371 adds the FCTN table (record ID and name). Version 370 and older saves initialize the two previous default factions, with existing town affiliations retained; old vanilla towns default to neutral. Loading a version-371 save requires the FCTN table, rejects duplicate/invalid records, and validates town affiliations after all chunks are loaded. Game initialization resets the catalog before save loading, so it does not leak between sessions. This changes the fork save format, not upstream compatibility. Use backups and distinct test filenames.

## Verification
1. Build the branch in Release, regenerate language files, and run CTest. Two new catalog test cases; expected total 106 if previous total was 104.
2. In scenario editor create a third faction, assign towns, rename it, verify the assignment and directory names update, and compare filtered counts/population.
3. Try duplicate/empty names; try deleting a faction with towns (must fail), reassign all its towns, then delete it (must succeed). Neutral cannot be modified.
4. Save and reopen a scenario containing a custom named faction and assigned town; start a normal game from the scenario, save/reload; verify the catalog and affiliations in both. Use a separate save name.
5. Open a version-370 backup, confirm migration preserves both old factions and affiliations; open an earlier vanilla save and confirm neutral towns. Start a fresh scenario and confirm custom factions do not leak from previous sessions. Test deleting all factions and saving/loading the empty catalog.
6. Report exact commit, build, CTest and manual results before merging.

## Deferred
Custom colors, capital designation, a standalone administration window, and automatic bulk reassignment on deletion. The current directory provides management controls and existing aggregate statistics; mutation buttons are disabled in normal play. No territorial or infrastructure ownership changes.
