# Cargo supply integration (v0.0.8, first slice)

Final accepted deliveries now credit the receiving faction's strategic stockpile, one abstract resource unit per accepted cargo unit. This is an accounting overlay, not a new physical cargo destination or replacement for OpenTTD's production chain.

## Cargo mapping

| Exact case-sensitive label | Resource |
| --- | --- |
| FOOD | Food |
| OIL_, FUEL, PETR | Fuel |
| STEL | Steel |
| COAL | Coal |
| BDMT | Construction materials |
| GOOD, ENSP, MNSP | Industrial supplies |
| EQPT | Equipment |

Labels are explicit compatibility conventions, not guaranteed to be present in every NewGRF. Unknown cargoes, passengers, mail, iron ore and other unmapped raw materials do not credit a reserve. OIL_ and GOOD are temporary abstract proxies. EQPT is an intended custom equipment label; no new physical cargo type is introduced. Cargo slot numbers and translated names are not used.

## Attribution and capacity

In DeliverGoodsToIndustry, credit the actual amount accepted by each industry, using that industry's associated town's affiliation. In DeliverGoods, credit only accepted_total minus accepted_ind to the station's associated town. This disjoint split prevents crediting industry deliveries twice. Rejected cargo, feeder transfers and neutral/missing factions do not receive credits. Existing industries may consume delivered cargo normally; the strategic reserve is an abstract ledger, not a second store of physical cargo. Source faction is not debited; company ownership does not determine the destination faction. All companies' qualifying deliveries count.

Saturate at 1,000,000,000 units; excess strategic credit is discarded without changing original transport acceptance/payment. Reserves persist using existing save version 373; no new fields. UI refreshes on credit and uses existing Town Directory. No consumption, production debit, route restrictions, blockade, or supply graph is added. Multiplayer determinism is intended but not tested; single-player is the initial target.

## Acceptance

1. Build Release successfully, regenerate language packs and run full CTest. Three additional unit cases cover label matching, disjoint shares, faction isolation and capacity. Check actual test count against previous build rather than assuming numbering.
2. In Scenario Editor create two affiliated towns and a neutral town; place coal mines and power stations near them, with each receiving industry associated with the intended town. Set coal reserves to zero. Save scenario and start normal game.
3. Build a coal route to a power station near an affiliated town. Check the selected faction's Coal reserve increases by accepted cargo units; company income and industry statistics continue normally. Repeat for the other faction. Confirm neutral destination produces no credit.
4. Build a forced-transfer leg at an intermediate station. Verify no reserve credit at transfer, then one credit at final acceptance. Test goods delivery to town houses, and a station serving multiple accepting industries if practical. Verify rejected cargo or unsupported cargo does not add reserves.
5. Set starting coal reserve to 999,999,995 in editor, deliver more than five units, verify cap and normal payment.
6. Save/reload a normal game with delivery-generated reserves and continue delivering; ensure no replay/double credit. Verify older v373 save compatibility and existing political map/UI.
7. Report automated and manual results before merging.

## Follow-up

Real production/consumption recipes, input/output stock balance, historical supply metrics, cargo definitions, regional logistics, and supply graph connectivity remain future work. The unit tests exercise the accounting model, not the engine-level cargo lifecycle; manual regression scenarios are required.
