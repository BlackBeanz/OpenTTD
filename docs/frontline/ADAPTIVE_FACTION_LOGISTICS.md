# Adaptive faction logistics — AI v3

Stacked on the accepted political overlay / town transitions feature. No native C++ or savegame schema changes; Project Ares is excluded.

## Behavior

- Verify company faction, capital and both town affiliations before building each planned road edge and before committing cached connectivity. The commands already issued before a change cannot be undone.
- A pilot whose political assignment is obsolete moves to a persisted retained-service list. No assets, existing orders or existing vehicles are destroyed, sold, stopped or transferred. A completed foreign route may continue using existing infrastructure.
- Select a new eligible affiliated connected town if available. If a retained service becomes eligible and the active slot is empty, prefer its existing record instead of purchasing duplicate assets. Do not recover a recorded retained vehicle as an unordered bus for another route.
- Recheck service political eligibility before facility construction, purchase and order/start commands. Existing cash checks and construction policies remain unchanged.
- v1/v2 saves default to an empty retained list. v3 persists retained service records as well as the current pilot. Install script v3 in the actual AI folder and keep it available for saved games.

## Manual acceptance

1. Start from the tested political transitions build. Switch the source branch, copy FrontlineRoadNetworkAI from extras/frontline-ai to the actual AI folder, restart, confirm version 3. No native rebuild is needed for this script-only delta.
2. Build a scenario with two factions, capitals and at least two other same-faction towns with connected roads. Allow FLRN to launch its pilot. Record vehicle ID, orders and station IDs.
3. Cause the pilot destination to transfer via the already-tested monthly mechanic. Verify the log announces retained assets, the old vehicle and orders remain, the road AI excludes lost towns from new plans, and it can select another affiliated connected town. Under Hostile policy no new forbidden road construction succeeds.
4. Repeat with a transfer during partial route or facility construction; verify subsequent commands defer rather than targeting obsolete affiliation. Existing partial infrastructure remains.
5. With no other eligible destination, allow the former destination to return to the faction; verify the retained service is restored without duplicating its recorded bus or facilities. Repeat with a save/reload while the service is retained. Test older v1/v2 AI saves.
6. Test company reassignment, capital relocation, lack of funds, and no available passenger engine. Recheck normal deliveries, warehouse balances, overlay and transitions.

## Boundaries

One active pilot planning slot, not a general multi-route fleet manager. Retained routes may continue earning revenue or incur losses; no fleet disposal, repair, route profitability analysis, vehicle replacement, or resource freight automation. A retained record restored while its former assets are invalid may require manual intervention (completed pilots are not repaired). Partial purchases interrupted by saving during a yielding command still have the previous prototype's recovery limitations. No guarantee that all existing infrastructure is connected. Commands already in flight cannot be rolled back. Runtime Squirrel compilation, save migration and gameplay require local verification.

Next: introduce a bounded freight-route planner for strategic resource deliveries, starting with one source and one warehouse per AI company.
