/* SPDX-License-Identifier: GPL-2.0-only */

/** @file ares.cpp Automated road-tank combat for paired fictional factions. */

#include "../stdafx.h"
#include "ares.h"
#include "faction.h"

#include "../company_base.h"
#include "../core/math_func.hpp"
#include "../effectvehicle_func.h"
#include "../news_func.h"
#include "../openttd.h"
#include "../roadveh.h"
#include "../strings_func.h"
#include "../timer/timer_game_tick.h"
#include "../window_func.h"

#include "../table/strings.h"

#include "../safeguards.h"

namespace frontline {

static constexpr uint ARES_PULSE_TICKS = 24;
static constexpr uint ARES_RANGE = 3;
static constexpr uint ARES_DAMAGE = 25;
static constexpr uint32_t ARES_HULL_PER_SUPPLY = 25;

struct AresTank {
	RoadVehicle *vehicle;
	uint damage = 0;
};

/**
 * Repair a live tank at a depot using the owning faction's Industrial Supplies.
 * @return The number of hull points restored.
 */
uint8_t RepairAresTank(RoadVehicle &vehicle)
{
	if (_game_mode != GameMode::Normal || vehicle.ares_hull == 0 || vehicle.ares_hull >= ARES_MAX_HULL ||
			!vehicle.IsPrimaryVehicle() || !vehicle.IsInDepot() || vehicle.vehstatus.Test(VehState::Crashed)) return 0;

	const Company *company = Company::GetIfValid(vehicle.owner);
	if (company == nullptr) return 0;
	const auto *faction = _faction_catalog.Find(company->political_faction);
	if (faction == nullptr) return 0;

	const uint32_t missing_hull = ARES_MAX_HULL - vehicle.ares_hull;
	const uint32_t available_supplies = faction->stockpile[static_cast<size_t>(Resource::IndustrialSupplies)];
	const uint32_t supplies_used = std::min(available_supplies, CeilDiv(missing_hull, ARES_HULL_PER_SUPPLY));
	if (supplies_used == 0 || !_faction_catalog.DebitResource(company->political_faction, Resource::IndustrialSupplies, supplies_used)) return 0;

	const auto repaired = static_cast<uint8_t>(std::min(missing_hull, supplies_used * ARES_HULL_PER_SUPPLY));
	vehicle.ares_hull += repaired;
	SetWindowDirty(WindowClass::VehicleView, vehicle.index);
	SetWindowDirty(WindowClass::TownDirectory, 0);
	return repaired;
}

/** Resolve one volley after normal vehicle movement, using a snapshot of eligible tanks. */
void AdvanceAresCombat()
{
	if (_game_mode != GameMode::Normal || TimerGameTick::counter % ARES_PULSE_TICKS != 0) return;
	if (std::ranges::none_of(_faction_catalog.Records(), [](const auto &entry) {
		return entry.second.front_partner != FactionID::Neutral;
	})) return;

	std::map<FactionID, std::vector<AresTank>> tanks;
	for (RoadVehicle *vehicle : RoadVehicle::Iterate()) {
		if (vehicle->ares_hull == 0 || vehicle->IsInDepot() || vehicle->vehstatus.Any({VehState::Hidden, VehState::Crashed})) continue;

		const Company *company = Company::GetIfValid(vehicle->owner);
		if (company == nullptr) continue;
		const auto *faction = _faction_catalog.Find(company->political_faction);
		if (faction == nullptr || faction->front_partner == FactionID::Neutral) continue;
		tanks[company->political_faction].push_back({vehicle});
	}

	/* Accumulate all damage before applying it so either side can return fire on the same pulse. */
	for (const auto &[id, attackers] : tanks) {
		const auto *faction = _faction_catalog.Find(id);
		auto defenders = tanks.find(faction->front_partner);
		if (defenders == tanks.end() || _faction_catalog.Find(defenders->first)->front_partner != id) continue;

		for (const AresTank &attacker : attackers) {
			AresTank *target = nullptr;
			uint best_distance = ARES_RANGE + 1;
			for (AresTank &defender : defenders->second) {
				const uint distance = DistanceManhattan(attacker.vehicle->tile, defender.vehicle->tile);
				if (distance > ARES_RANGE) continue;
				if (target == nullptr || distance < best_distance ||
						(distance == best_distance && defender.vehicle->index < target->vehicle->index)) {
					target = &defender;
					best_distance = distance;
				}
			}
			if (target != nullptr) target->damage += ARES_DAMAGE;
		}
	}

	for (const auto &[id, defenders] : tanks) {
		for (const AresTank &defender : defenders) {
			if (defender.damage == 0) continue;
			RoadVehicle *vehicle = defender.vehicle;
			if (defender.damage >= vehicle->ares_hull) {
				vehicle->Crash();
				AddTileNewsItem(GetEncodedString(STR_FRONTLINE_ARES_TANK_LOST, _faction_catalog.Find(id)->name), NewsType::General, vehicle->tile);
			} else {
				vehicle->ares_hull = static_cast<uint8_t>(vehicle->ares_hull - defender.damage);
				CreateEffectVehicleRel(vehicle, 0, 0, 4, EV_EXPLOSION_SMALL);
			}
			SetWindowDirty(WindowClass::VehicleView, vehicle->index);
		}
	}
}

} // namespace frontline
