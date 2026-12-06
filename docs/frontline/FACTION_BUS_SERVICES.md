# Pilot faction passenger service (v0.1.0c)

This updates the existing opt-in Frontline Road Network AI (FLRN) to version 2; it is not a replacement for Frontline Capital AI. The existing faction road planner remains in place. Once it has a linked non-capital faction town, the AI attempts one pilot bus service between the capital and nearest linked town (stable town ID tie break). The service attempt runs before each next road link.

## Service rules
- Choose the cheapest buildable non-articulated road vehicle with a positive passenger capacity and power on ordinary roads.
- Search connected roads near each town anchor. Candidate bus stop sites are within eight tiles of the centre, clear/flat and politically permitted, with positive passenger production and acceptance >= 8 in a three-tile catchment.
- Build two distinct bus stations and a capital road depot through normal paid NoAI commands. Connect their entrances to the existing roads. The AI verifies bidirectional connectivity from the depot road to each station road using a bounded existing-road search before purchase.
- Retain the normal 20,000 cash threshold before new construction commands; require price plus that threshold before purchasing a bus. These are cash checks, not a hard post-construction spending floor. Existing road construction may continue when a pilot attempt is deferred.
- Buy one bus, append normal orders to both stations and start it. No forced full loads or additional cargo are introduced.
- Persist the pilot town, planned/actual facility tiles, vehicle ID and completion flag alongside v1 road anchors. A v1 save can load into v2. Reuse existing recorded facilities; recover a stopped unordered passenger bus in the dedicated depot if possible. Do not buy further buses once the pilot has completed. Reassignment of the company/capital does not automatically demolish or rebuild old service assets.
- No changes to C++ or savegame schema (377). All service commands are subject to normal authority and political road restrictions.

## Acceptance
1. On a working build of feature/faction-road-networks, switch to feature/faction-bus-services and copy the updated FrontlineRoadNetworkAI directory into the actual ai directory. Restart OpenTTD, verify version 2 is shown in AI settings. No C++ rebuild is needed for this delta if the previous branch was compiled successfully.
2. Use a flat temperate 256x256 scenario with at least two same-faction towns (ideally population >1000, about 15–30 tiles apart), existing town roads, a designated capital, normal cash, available passenger buses and the Road Network AI selected. Start fresh or load a v1 network save.
3. Observe connection of a town and construction of two bus stops and a connected depot. Stops should accept and produce passengers. Watch AI debug log for "Pilot bus service launched: capital to ...".
4. Verify the company's single passenger bus has two valid station orders, leaves depot and carries passengers in both directions. Inspect vehicle income and company cash after several economy months; earning revenue is not the same as a guarantee of net profitability. Confirm standard purchase and operating costs apply.
5. Save/reload after partial facility construction and after launch, verify progress and no duplicate bus orders or duplicate completed pilot vehicle. Test insufficient cash, unavailable engine, blocked station site and disconnected road. No script crash or unauthorized construction expected.
6. Confirm additional road links can continue after service launch, foreign restrictions still apply, and the original Capital AI remains selectable. Existing full regression suite should remain passing.

## Limitations
This is a single-service prototype, not a profitable full transport AI. It does not choose the most profitable town, handle road repairs after service launch, replace aging/crashed vehicles, dynamically resize fleet, recover every partial-construction/save failure, abandon impossible pilot destinations, fund loans, or guarantee solvency. Site selection and catchment radius are provisional for standard temperate bus service. No automatic route expansion or strategic warehouse supply yet. Squirrel keyword and API review performed; live script compile/runtime and profitability not independently verified.
