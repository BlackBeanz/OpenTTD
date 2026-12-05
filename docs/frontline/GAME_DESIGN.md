# Game design — initial rules

## Loop
Extract resources → manufacture goods → move cargo → satisfy civilian and scenario demand → unlock campaign progression → expand economic responsibilities.

## Prototype content
Start with existing coal, ore, steel and goods as placeholders; use a later NewGRF to add fictional general supplies and civilian necessities. Keep custom recipes small and tune through playtesting. The simulation uses invented abstract demand and progress, not real military models.

## Towns
Faction affiliation, civilian demand, satisfaction and strategic value. Towns must remain viable; unmet demand should produce understandable warnings and gradual penalties. Initial ownership is scenario-defined.

## Depots
Inventory per cargo, finite capacity, delivery ledger and consumption schedule. No double-counting of station transfers. UI shows stock, incoming deliveries, demand and shortages. Define deterministic overflow behavior and test it.

## Campaign
One abstract front consuming fictional supplies, with a simple bounded progress meter. Progress changes only on periodic simulation updates, with a grace period to respond to shortages. Initially scripted rival behavior. No individual combat units or real-world operational modeling.

## Economy
Retain ordinary transport and construction mechanics initially. Introduce scenario incentives before revising company revenue, taxation, or bankruptcy. No permanent loss from a single missed delivery.

## UX
Faction summary, town affiliation, depot stock, trend and alerts. Explain why campaign progress changes. Test player comprehension before adding new resources.
