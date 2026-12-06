/* SPDX-License-Identifier: GPL-2.0-only */

/** @file ares_combat.cpp Tests for tank combat and depot repairs. */

#include "../stdafx.h"

#include "../3rdparty/catch2/catch.hpp"
#include "../company_base.h"
#include "../core/backup_type.hpp"
#include "../news_func.h"
#include "../openttd.h"
#include "../roadveh.h"
#include "../strategy/ares.h"
#include "../strategy/faction.h"
#include "../timer/timer_game_tick.h"
#include "mock_spritecache.h"

#include "../safeguards.h"

TEST_CASE("Project Ares tank combat and depot repairs")
{
	using namespace frontline;

	struct Cleanup {
		~Cleanup()
		{
			InitNewsItemStructs();
			_vehicle_pool.CleanPool();
			_company_pool.CleanPool();
			_faction_catalog.Clear();
		}
	} cleanup;
	AutoRestoreBackup mode(_game_mode, GameMode::Normal);
	AutoRestoreBackup tick(TimerGameTick::counter, uint64_t{24});
	Map::Allocate(64, 64);
	MockGfxLoadSprites();

	constexpr FactionID north = FactionID::NorthernFederation;
	constexpr FactionID south = FactionID::SouthernRepublic;
	_faction_catalog.Reset();
	REQUIRE(_faction_catalog.SetFront(north, south));

	REQUIRE(Company::CanAllocateItem());
	Company *a = Company::Create();
	REQUIRE(Company::CanAllocateItem());
	Company *b = Company::Create();
	a->political_faction = north;
	b->political_faction = south;

	const auto make_vehicle = [](CompanyID owner, uint x, uint y, uint8_t hull) {
		REQUIRE(RoadVehicle::CanAllocateItem());
		RoadVehicle *vehicle = RoadVehicle::Create();
		vehicle->SetFrontEngine();
		vehicle->owner = owner;
		vehicle->tile = TileXY(x, y);
		vehicle->x_pos = x * TILE_SIZE;
		vehicle->y_pos = y * TILE_SIZE;
		vehicle->cargo_type = CargoType{0};
		vehicle->ares_hull = hull;
		return vehicle;
	};

	SECTION("Paired factions resolve volleys simultaneously")
	{
		RoadVehicle *attacker = make_vehicle(a->index, 10, 10, ARES_MAX_HULL);
		RoadVehicle *low_id = make_vehicle(b->index, 10, 12, ARES_MAX_HULL);
		RoadVehicle *high_id = make_vehicle(b->index, 12, 10, ARES_MAX_HULL);
		RoadVehicle *civilian = make_vehicle(b->index, 11, 10, 0);
		RoadVehicle *garaged = make_vehicle(b->index, 10, 11, ARES_MAX_HULL);
		garaged->state = RVSB_IN_DEPOT;
		RoadVehicle *hidden = make_vehicle(b->index, 9, 10, ARES_MAX_HULL);
		hidden->vehstatus.Set(VehState::Hidden);
		RoadVehicle *distant = make_vehicle(b->index, 10, 14, ARES_MAX_HULL);

		AdvanceAresCombat();

		CHECK(attacker->ares_hull == 50);
		CHECK(low_id->ares_hull == 75);
		CHECK(high_id->ares_hull == ARES_MAX_HULL);
		CHECK(garaged->ares_hull == ARES_MAX_HULL);
		CHECK(hidden->ares_hull == ARES_MAX_HULL);
		CHECK(distant->ares_hull == ARES_MAX_HULL);
		CHECK_FALSE(civilian->vehstatus.Test(VehState::Crashed));

		REQUIRE(_faction_catalog.SetFront(north, FactionID::Neutral));
		TimerGameTick::counter += 24;
		AdvanceAresCombat();
		CHECK(attacker->ares_hull == 50);
		CHECK(low_id->ares_hull == 75);
		REQUIRE(_faction_catalog.SetFront(north, south));

		attacker->ares_hull = 25;
		low_id->ares_hull = 25;
		TimerGameTick::counter += 24;
		AdvanceAresCombat();

		CHECK(attacker->vehstatus.Test(VehState::Crashed));
		CHECK(low_id->vehstatus.Test(VehState::Crashed));
		CHECK(attacker->ares_hull == 0);
		CHECK(low_id->ares_hull == 0);
		CHECK(high_id->ares_hull == ARES_MAX_HULL);
	}

	SECTION("Only depot repairs debit the tank's faction reserve")
	{
		constexpr Resource supplies = Resource::IndustrialSupplies;
		const auto balance = [](FactionID id) { return _faction_catalog.Find(id)->stockpile[static_cast<size_t>(supplies)]; };

		RoadVehicle *tank = make_vehicle(a->index, 10, 10, 40);
		RoadVehicle *civilian = make_vehicle(a->index, 10, 10, 0);
		civilian->state = RVSB_IN_DEPOT;
		REQUIRE(_faction_catalog.SetResource(north, supplies, 1));
		REQUIRE(_faction_catalog.SetResource(south, supplies, 10));

		CHECK(RepairAresTank(*tank) == 0);
		CHECK(RepairAresTank(*civilian) == 0);
		CHECK(balance(north) == 1);

		tank->state = RVSB_IN_DEPOT;
		CHECK(RepairAresTank(*tank) == 25);
		CHECK(tank->ares_hull == 65);
		CHECK(balance(north) == 0);
		CHECK(RepairAresTank(*tank) == 0);

		REQUIRE(_faction_catalog.SetResource(north, supplies, 3));
		CHECK(RepairAresTank(*tank) == 35);
		CHECK(tank->ares_hull == ARES_MAX_HULL);
		CHECK(balance(north) == 1);
		CHECK(RepairAresTank(*tank) == 0);
		CHECK(balance(north) == 1);
		CHECK(balance(south) == 10);
	}
}
