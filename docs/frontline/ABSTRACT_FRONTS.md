# Abstract campaign fronts (v0.0.9 prototype)

A front is a reciprocal pairing of two distinct non-neutral factions. Each faction can participate in at most one front at a time. This is a fictional strategy-game supply mechanic, not a physical map object or battle simulation.

## Setup
In the offline Scenario Editor, open Town Directory and choose a non-neutral faction. In the new front dropdown choose an available opposing faction. Both factions are paired immediately. The status line displays the last completed supply result for the selected faction and its partner. Before the first economy month it displays Pending. Choose No campaign front from either side to dissolve the pairing. An active pairing cannot be replaced until dissolved, and prevents deletion of either faction. Fronts are read-only during normal gameplay.

## Monthly supply
After all existing civilian consumption and equipment production, each paired faction independently attempts to fund up to four abstract supply packages from its own national reserves. Each package consumes one unit each of fuel, industrial supplies, and equipment. Only complete packages are charged. Last-month supply is displayed as funded packages / four. The value is historical, not a live forecast. No supply is charged in the editor, during save/load, or to unpaired factions. No stock becomes negative. There is no random outcome, combat, territory change, or victory rule. The fixed four-package target is a provisional gameplay balancing choice, not a real-world logistical estimate.

## Persistence
Save version 376 adds reciprocal partner IDs and a bounded last-month supply result (255 means not evaluated) to faction records. Load validates all links after the complete faction catalog is available. Old saves initialize no fronts and retain prior inventories and economic reports. Resetting the catalog removes all fronts. Back up old saves before upgrading.

## Acceptance
1. Compile Release, regenerate language packs, run all CTest cases (three new model tests).
2. In editor create a pair of factions. Verify reciprocal status, self-pair exclusion, third-party exclusion, removing from either side, and faction deletion protection. Save and start the scenario.
3. For an isolated numerical test, use two factions with no affiliated towns (neutral towns can still exist), no deliveries, and initial fuel/supplies/equipment respectively 10/10/10 and 1/10/10. No civilian demand or manufacturing occurs. After one economy month expect first side 4/4 and reserves 6/6/6; second side 1/4 and reserves 0/9/9. After another month expect first side 4/4 and second side 0/4 with no partial debits. Unpaired factions remain unchanged.
4. For populated factions, confirm front consumption occurs after monthly civilian demand and manufacturing. Supply resources by warehouse and verify next-month results improve.
5. Save and reload both before and after a month transition; confirm front links and results persist with no replay. Load v375 backup and verify no active front. Check editor does not drain inventories, normal play does not change pairings, and existing transport behavior and map remain intact.

## Deferred
Multiple fronts per faction, named front entities, physical front locations, regional inventory, campaign progress and victory conditions, persistent territory painting, full administration window. No map changes or combat outcomes in this slice. Full Windows compilation and runtime integration require local verification.
