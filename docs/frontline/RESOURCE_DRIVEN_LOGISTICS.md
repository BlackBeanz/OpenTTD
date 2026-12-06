# Resource-driven logistics pilot — FLRN v6

Based on the user-confirmed v5 test: actual coal deliveries increase faction reserves and the AI correctly designates the warehouse. Other regression cases (including save/reload) remain unconfirmed. No Project Ares changes.

## Native read-only API
AICompany.GetFactionCargoShortfall(cargo) returns -1 for invalid, unmapped or passenger cargo or a missing/neutral faction; 0 for no completed economic month or sufficient stock; otherwise max(0, last completed monthly demand - current reserve). Uses the same native cargo label mapping as deliveries, and current faction identity. No direct resource transfer, save schema or front simulation change. Different cargo labels mapped to the same resource share its shortage. This is one-month civilian/production demand, not a forecast or total front-supply requirement.

## AI v6 behavior
Select cheapest buildable default-cargo truck per mapped cargo, then rank by descending absolute shortfall, coal as a tie breaker, then price and engine ID. Test up to seven affordable cargo choices, falling through if no feasible producing industry and route exists. Retain the existing v5 construction/political restrictions, warehouse acceptance, paid purchase and ordinary cargo orders. Before the first monthly report or when shortages are all zero, coal is the preferred fallback; other mapped cargoes may be tried if infeasible. Existing v4/v5 planned/completed coal routes remain intact. No new route is created once a pilot completes, and shortages are sampled at planning time only. Does not refinance, refit, replace vehicles, allocate among multiple companies, or guarantee profitability.

## Acceptance
1. Fetch feature/resource-driven-logistics, rebuild native Release and language packs, run full CTest. Copy the FLRN directory to actual AI installation. Start fresh scenario; explicitly reselect v6 (previous scenario retained v2 in testing). Check running company's debug title and startup marker.
2. Regression: coal-only map with suitable truck, mine, capital, roads and cash. Confirm ordinary coal route and matching warehouse credit; use previous v5 acceptance.
3. Temperate map with coal and oil sources accessible by roads, default coal/oil trucks, clear capital receiver sites outside competing industry acceptance, and sufficient money. Arrange reserves so coal covers its last monthly demand and fuel does not; let at least one economy month complete before AI route selection (e.g. delay AI start). Check the debug evaluation message shows OIL_ shortfall and the selected route delivers to a warehouse; inspect fuel reserve before/after delivery. Oil is the existing abstract fuel proxy.
4. Invert reserves with a new scenario, allow monthly report, confirm coal is ranked ahead when its shortfall is higher than all feasible alternatives. Verify unavailable trucks/industries fall back to a feasible alternative; a neutral company or unmapped cargo cannot receive a shortage score.
5. Test zero-demand fallback before first month; save/reload v5 and v6 records, verify existing assets and orders are preserved; check warehouse designation and political restrictions. No duplicated routes or synthetic cargo credit.
6. Report actual build, runtime and delivery results. Native API and Squirrel source have been inspected; no native build, generated binding execution or runtime test performed in the assistant environment.

Next: multi-route fleet management, resource-specific demand beyond monthly civilian/production report, profitability and cross-company coordination.
