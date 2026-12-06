# Monthly strategic resource cycle (v0.0.8.2)

This is a first balancing prototype. It runs once per economy-month transition in normal gameplay, using the existing company monthly timer. It does not run in the scenario editor or on loading a save. All quantities are deterministic integers; there is no random production or wall-time dependence.

## Civilian consumption

For total population P of all towns assigned to a non-neutral faction, monthly demand is rounded upward:
- Food: ceil(P / 100).
- Fuel: ceil(P / 500).
- Coal: ceil(P / 250).

Each demand is enabled only if at least one valid cargo label mapped to that resource exists in the current cargo set. This prevents vanilla temperate worlds from having unavoidable civilian food demand. Consume the lesser of demand and reserve. A shortage does not make stock negative, cause casualties, change town growth, or affect original OpenTTD industry mechanics. All demand/consumption counters are bounded to the existing billion-unit inventory limit.

## Equipment production

After civilian consumption, target ceil(P / 1000) equipment batches per month. Each batch consumes 2 steel, 1 industrial supplies and 1 fuel and produces 1 equipment. Actual batches are limited by all three input balances and equipment output headroom. Partial batches are never produced or charged. Pre-seeded input reserves can be used even if that cargo is unavailable in the climate; production demand may therefore remain unmet when an input is unavailable. Equipment cargo itself need not exist. Construction materials are reserved for later use. No town population means no consumption or production.

## Reporting and saves

The Town Directory's selected resource shows last completed month's used/demand/unmet units. Fuel includes civilian and production demand. Equipment output is shown separately. The report is historical, not a live forecast or delivery-rate statistic. Stockpile balances update immediately. Save version 375 adds demand, consumed, equipment output and completion fields to FCTN. Earlier saves retain balances and start without a completed report. Saving/reloading does not itself run a cycle.

## Manual acceptance

1. Compile successfully, regenerate language packs, run full CTest. Three added model cases.
2. In temperate climate create a faction with approximately 1,000 population, seed 20 coal, 20 fuel, 20 steel, 20 industrial supplies, zero equipment and food. Start a normal game, pause before month rollover, check actual population. Do not run deliveries during the baseline test.
3. At exactly P=1,000 after one economy month, expect coal 16, fuel 17, steel 18, industrial supplies 19, equipment 1; no civilian food demand. At other populations use the formulas. Check used/demand/unmet report. Verify no resource changes before month boundary, no changes while paused, and exactly one cycle each month.
4. Repeat with empty/insufficient balances, full equipment reserve, zero-town faction and neutral towns. Test climate with FOOD cargo. Check no negative balances, no partial batches, no consumption of construction materials. Test separate factions.
5. Supply resources using existing freight stations and warehouses, confirm deliveries offset demand. Save/reload with completed report, verify identical balances/report until next month. Load v374 save and verify no report until first transition. Verify scenario-editor reserves do not drain.
6. Verify vanilla regression tests and normal transport income, UI sizing and resource selection. Check calendar and wallclock economy time modes if practical.

## Limitations

Rates and recipe are provisional, nationally pooled, and not calibrated to actual production volumes. No physical production buildings, regional distribution, shortage penalties, autonomous faction trade, or front simulation. Equipment production is an abstract inventory recipe; existing cargo/industry mechanisms are unchanged. Full engine compilation, persistence and runtime verification pending.
