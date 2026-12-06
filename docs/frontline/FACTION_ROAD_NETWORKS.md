# Faction road network experiment

## Goal
Compare AI-driven road development with the existing capital bootstrap AI. This experiment creates an opt-in NoAI named Frontline Road Network AI. It is separate from Frontline Capital AI; no world-generator road changes, automatic AI installation, vehicle services, or new savegame fields are introduced.

## Algorithm
The new AI waits for a non-neutral company affiliation and valid faction capital, then identifies existing road anchor tiles within eight Manhattan tiles of each affiliated town centre. It starts with the capital anchor, chooses the nearest available pair of connected and unconnected town anchors (stable town ID tie-break), and searches for a route with bounded A* (cost 1 for existing bidirectional road edges, 4 for candidate new edges; Manhattan heuristic). Each completed route adds another town anchor to the connected set. Routes can reuse neutral or foreign existing roads; new road bits must pass the same political construction gate as manual road building. New road candidates are limited to buildable flat non-water tiles; occupied buildings are avoided. Ordinary OpenTTD road commands handle ownership, slope and actual costs. No bridges, tunnels, terraforming or building demolition.

The current bounds are 96 tiles direct anchor separation, 128 edges maximum planned route, 8000 node expansions per search, three attempts per pair and a 20,000 cash threshold before starting each new edge. These are provisional experiment settings, not a guarantee of preserving the exact cash floor. A failed edge is excluded for the next attempt. Failed pairs are deferred until the next sweep; already constructed partial roads remain and can be reused. The AI does not create towns or automatically buy vehicles. It does not repair every lost connection; saved completed anchors are reset if membership, capital or anchor selection changes. The current route is replanned on reload, reusing existing road bits.

## Install and run
Build the fork on feature/faction-road-networks; the generated AI API gains AICompany.GetFactionID, AICompany.CanBuildFactionRoadAt and AITown.GetFactionID. Copy extras/frontline-ai/FrontlineRoadNetworkAI into the build's ai directory or the OpenTTD user ai directory. Restart to scan scripts. Select Frontline Road Network AI explicitly in a competitor slot; enable competitors. Create a flat temperate 256x256 test scenario with 3-4 same-faction towns about 15-40 tiles apart, a valid capital and ordinary town roads. Add a foreign town and capital nearby. Set council attitude to Hostile. Assign player company to the other faction or leave neutral; the new AI is assigned the first unrepresented capital-owning faction in stable order. Check the Company window and AI debug log. Test with normal funds.

## Acceptance
- Release build and full existing CTest pass; generated script API is available, no script exceptions.
- AI waits without affiliation/capital; selects only affiliated towns as targets.
- At least two separated affiliated town road networks become connected to the capital by bidirectional road links; existing roads reused.
- A neutral corridor can be used; Hostile foreign claimed land cannot receive new road construction. Existing foreign roads can be traversed.
- Obstacle, water and rough terrain tests cause rerouting or deferral rather than demolition or crashes.
- Budget threshold defers further building; actual costs are charged normally.
- Save and reload with the script installed; completed anchor state persists, partial work can be replanned without paying for already-connected road bits.
- Original capital AI remains selectable; existing economic/warehouse/front behavior unaffected.

## Next experiment
Natural pre-generated roads would be a separate scenario/world generation option, ideally using a similar graph of town connections with an engine-owned road builder, but generated roads would need a separate policy for ownership, terrain, costs and map generation order. Do not add generation logic until the AI road experiment is tested.

Stacked on PR #19; PR #18 also remains pending merge. Full Windows compilation and live Squirrel execution have not been verified here.
