# Project Ares tank prototype

Project Ares adds automated skirmishes to paired fictional factions. Companies supply the chassis and patrol orders. The faction uses Equipment from its existing stockpile to commission the tank and automatically chooses targets during gameplay. The tank uses its underlying road vehicle's pathfinder, infrastructure access and orders. Use road waypoints for patrols, or stop outside the depot to guard a tile.

## Setup

1. In the scenario editor, create two factions, pair their campaign fronts, and give each at least 4 Equipment in the Town Directory. Use a test map with a connected road and two depots or enough room to build them. Save the scenario and start it in single-player.
2. Use the company windows to affiliate one company with each side. To stage both sides by hand, start a second company with `start_ai` and use the Sandbox Options company switch. Pause while staging the vehicles where practical.
3. Buy a non-articulated road vehicle for each company. Keep both stopped in their depots. Open the console and run `ares_tank` to see their vehicle IDs. Run `ares_tank commission <vehicle-id>` for each side. The command is an offline setup tool and can commission a chassis owned by an AI company.
4. Use ordinary road orders to send both tanks toward the same section of road. Run `ares_tank` or open a tank's vehicle window to inspect its current hull. The same command lists stopped, eligible chassis. To decommission, stop the tank in a depot and run `ares_tank retire <vehicle-id>`. Retiring gives no equipment refund.

## Rules

- A commission costs 4 Equipment and starts with 100 hull. Warehouses and existing production can replenish the faction's Equipment reserve. Civilian vehicles can run beside the tanks.
- Tanks fire automatically at the nearest tank belonging to the company's reciprocal front partner within 3 tiles measured in Manhattan distance. Equal distances favour the lowest vehicle ID. Distance is measured on the map grid. Height and line of sight do not affect it.
- Every 24 simulation ticks, each eligible tank can deal 25 damage. Damage lands simultaneously, and a destroyed tank uses the standard road wreck and cleanup. An impact effect marks a surviving hit, and news reports tank losses.
- Tanks outside depots can shoot while moving or stopped. Hidden vehicles and vehicles inside depots are out of combat. Ownership and faction changes follow the owning company.
- Tanks repair automatically on depot arrival. Each faction Industrial Supply restores up to 25 hull. The depot repairs as much as the reserve allows, and a shortfall does not delay normal depot orders. Use `ares_tank repair <vehicle-id>` on a stopped tank in a depot after replenishing the reserve. Goods and compatible industrial supply cargo can replenish it through strategic warehouses.
- Save version 379 stores hull on the road vehicle. Version 378 and earlier start all road vehicles as civilian. Cloning buys a civilian chassis. Renewal carries hull over to another eligible chassis, and a wreck loses its commission.
- This slice uses depot commissioning and ordinary route assignment for both sides. Automatic tank purchasing and patrol planning and combat-driven town capture are future work. The existing campaign rules still govern town transfers.

## Manual acceptance

1. Verify each commission deducts 4 Equipment. Repeat commission on the same tank and try an unaffordable commission. Neither attempt should debit Equipment. Verify the in-depot retire command and a fresh paid commission.
2. Stage a 1v1 with both tanks stopped within 3 tiles outside a depot. Verify both take damage together and both wreck on the fourth volley. Confirm that a nearby civilian vehicle and an allied tank are undamaged.
3. Patrol with waypoints on a connected road, then test the same route with a break in the road. Confirm movement and routing use ordinary OpenTTD behaviour. Save with a damaged tank, reload, and verify hull and orders resume correctly.
4. Send a tank with 50 hull to a depot with 1 Industrial Supply in its faction reserve. Verify it leaves or stops with 75 hull and the reserve falls to zero. With the tank stopped in a depot, deliver supplies through a strategic warehouse and run `ares_tank repair <vehicle-id>`. Verify it reaches 100 hull and a second repair uses no supplies.
5. Load a copy of a pre-Ares save and confirm it has no commissioned tanks. In a fresh normal transport game, check that ordinary road vehicles still run and their standard captions display.

## Secondary visual test

Build the art branch and use its generated `baseset` directory. Commission a road vehicle in a depot and compare it with an identical civilian chassis. The commissioned vehicle uses the tank artwork in the world and vehicle views. Drive it around turns, compare companies with distinct liveries, then retire it and check that its original sprite returns. Load an existing game with commissioned tanks to check that the artwork applies immediately.

The eight direction slots use six distinct poses from the supplied sheet. North and south reuse diagonal art at this scale. The lower emblem and marker concepts are reserved for a later UI pass. If the optional art file is absent, commissioned tanks use the chassis sprite.
