# Faction management, part 1 (v0.0.3)

This update uses the existing fixed political roster; it does not introduce dynamic factions, capitals, editable names or colours. It deliberately avoids a new save version.

## Interface
- In the offline Scenario Editor, click the Faction dropdown on a town window and choose Neutral, Northern Federation or Southern Republic.
- Open Town Directory from the map/town menu. Choose All factions, Neutral, Northern Federation or Southern Republic.
- The directory combines faction and existing text filtering, and displays listed town count and population for the filtered result. Clear the name filter for full faction totals. All factions with no name filter retains the normal world-population display.
- Affiliation changes invalidate the directory to rebuild the list; selection still uses the existing validated editor command.

## Verification
1. Build Release and regenerate language packs; run CTest (one additional faction filter case; expected total 104 if prior total was 103).
2. In an offline scenario create at least three towns and assign one to each option. Verify the dropdown reflects current affiliation.
3. Open the Town Directory (map menu in the editor); select each faction and compare population against the individual towns. Test name filtering, all factions, and empty results.
4. Change affiliation while the directory is open; confirm old/new lists and totals update. Delete a town and check its removal.
5. Save and reload a test scenario, verify affiliations and directory results; repeat in a normal game loaded from the scenario. Test a backup of an older vanilla save.
6. Record branch SHA, test output and manual results before merging.

Full engine compilation and manual verification remain pending. Dynamic roster management requires a separate authoritative persisted faction catalog, validated editor commands and migration of version-370 saves.
