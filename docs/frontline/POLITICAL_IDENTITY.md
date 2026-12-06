# Political identity (v0.0.5, first slice)

Faction records now contain a display colour (the 16 OpenTTD company palette indices, independent of actual company ownership) and an optional capital town. Neutral has no editable record. Defaults: Northern Federation blue, Southern Republic red, other factions grey. Colours need not be unique.

## Scenario editor workflow
- Open Town Directory, select a non-neutral faction and use its colour dropdown. Towns show a colour swatch in their town window and directory rows.
- Open an affiliated town, click Capital to designate it. Click again to clear. Designating another town replaces the old capital. Neutral towns cannot be capitals.
- Town windows say Capital of instead of Faction for the designated town; directory rows mark capitals. The directory's capital button locates the selected faction's capital.
- Reassigning or deleting the capital town clears the original faction's capital. Town pool reset clears the entire catalog on new game/load as before. Normal play displays the data but cannot modify it.

## Save format
Fork version 372 extends FCTN with colour (U8) and capital (U16, 65535 = none). Old saves retain names/affiliations and get default colours, with no capitals. Invalid colours or capitals that are absent or belong to another faction are rejected. Keep backups; upstream compatibility is not guaranteed.

## Acceptance tests
1. Build Release, regenerate language files, run CTest (two new cases, expected 108 if previous total 106).
2. Create a custom faction and assign at least two towns. Change its colour in the directory; verify town and directory swatches. Verify neutral stays grey.
3. Set a capital, check town and directory indicators and click the directory capital button to centre the map.
4. Set another town as capital, check the first loses designation. Toggle off, restore, reassign the capital town, and verify the former faction has no capital. Repeat with deletion and recreation of a capital town.
5. Save a scenario with a custom colour and capital. Reload the scenario and a game derived from it, confirming both attributes and affiliation survive. Load a version-371 backup and confirm defaults and old affiliations. Check regular gameplay and a fresh scenario.
6. Report build, tests, and runtime results before merging.

Map-wide political overlays, colored viewport labels, and a dedicated administration window are deferred. The existing directory is the first management interface.
