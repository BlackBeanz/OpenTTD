# Political minimap (v0.0.6)

## How to use
Open the usual smallmap in Scenario Editor or normal gameplay. Select the new goal-icon button with tooltip "Show political territories and capitals". The caption becomes Map - Political. The existing Owners mode continues to display actual company property.

## Territory model
For each minimap sample, use OpenTTD's nearest-town Manhattan-distance spatial index (ties resolved by TownID), with a 64-tile inclusive influence radius. The nearest town determines political affiliation; if it is neutral, or no town is in range, the land is neutral/unclaimed. The model is geometric, not pathfinding: water is displayed as water but does not block influence across it. Water-type tiles other than dry coast and void tiles are excluded from political land. No transport permissions or tile ownership are modified. Capitals are markers only and do not extend the radius.

The minimap samples the centre of each zoom-level tile group. Black borders are drawn where the next east/south land sample has a different faction ID, including neutral boundaries; colours need not be unique. White, black-bordered squares mark capitals regardless of the town-name toggle. The legend lists live faction names and colours. The existing periodic minimap redraw updates changes to town location, affiliation, faction colour and capital. At zoomed-out scales small enclaves can disappear, and borders are one sample wide. This is a derived visualization, not saved territorial tile data. Save format stays at version 372.

## Acceptance tests
1. Build Release, regenerate language packs and run CTest. Two added cases; expected 110 if previous total 108.
2. Generate a small map, place at least two towns within 128 tiles of each other, affiliate them to different factions, and leave a third neutral. Open political minimap; confirm colour regions, neutral land, boundaries and water.
3. Change a faction colour/name and reassign a town while minimap is open. Confirm legend and regions update; delete/create towns and repeat. Set/relocate/clear a capital; verify markers, including with town names hidden.
4. Test zooming, panning, resizing, reopening, clicking to navigate and switching all existing minimap modes. Test empty scenario, one faction, shared colours, many factions and long names. Check performance on larger maps and at distant zoom levels.
5. Save/reload a scenario and a normal game with factions, confirm regenerated territories and unchanged ownership. Load a prior v372 save and check existing gameplay.
6. Report build, tests and manual results before merging.

## Deferred
Manual borders, persistent tile-level sovereignty, map viewport overlay, explicit maritime borders, population-weighted influence, supply-driven expansion, and a dedicated administration window. Performance and graphical layout require local verification; there are no full-engine rendering tests in this PR.
