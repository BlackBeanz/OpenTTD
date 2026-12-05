/* SPDX-License-Identifier: GPL-2.0-only */

/** @file faction_registry.cpp Test the standalone strategic affiliation registry. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../strategy/faction.h"

#include "../safeguards.h"

TEST_CASE("Frontline faction registry - faction identity")
{
	using namespace frontline;
	FactionRegistry registry;
	constexpr FactionID a{1}, b{2};
	CHECK_FALSE(registry.AddFaction(FactionID::Neutral));
	CHECK(registry.AddFaction(a));
	CHECK_FALSE(registry.AddFaction(a));
	CHECK(registry.AddFaction(b));
}

TEST_CASE("Frontline faction registry - validated affiliation")
{
	using namespace frontline;
	FactionRegistry registry;
	constexpr FactionID a{1}, b{2}, unknown{3};
	constexpr TownKey town{10}, missing{11};
	REQUIRE(registry.AddFaction(a));
	REQUIRE(registry.AddFaction(b));
	CHECK_FALSE(registry.GetAffiliation(town).has_value());
	REQUIRE(registry.AddTown(town));
	CHECK_FALSE(registry.AddTown(town));
	CHECK(registry.GetAffiliation(town).value() == FactionID::Neutral);
	CHECK_FALSE(registry.SetAffiliation(missing, a));
	CHECK_FALSE(registry.SetAffiliation(town, unknown));
	CHECK(registry.GetAffiliation(town).value() == FactionID::Neutral);
	REQUIRE(registry.SetAffiliation(town, a));
	CHECK_FALSE(registry.AddTown(town));
	CHECK(registry.GetAffiliation(town).value() == a);
	CHECK_FALSE(registry.SetAffiliation(town, unknown));
	CHECK(registry.GetAffiliation(town).value() == a);
	REQUIRE(registry.SetAffiliation(town, b));
	CHECK(registry.GetAffiliation(town).value() == b);
	REQUIRE(registry.SetAffiliation(town, FactionID::Neutral));
	CHECK(registry.GetAffiliation(town).value() == FactionID::Neutral);
}

TEST_CASE("Frontline faction registry - town lifecycle")
{
	using namespace frontline;
	FactionRegistry registry;
	constexpr FactionID a{1};
	constexpr TownKey town{10};
	REQUIRE(registry.AddFaction(a));
	REQUIRE(registry.AddTown(town));
	REQUIRE(registry.SetAffiliation(town, a));
	CHECK(registry.RemoveTown(town));
	CHECK_FALSE(registry.RemoveTown(town));
	CHECK_FALSE(registry.GetAffiliation(town).has_value());
	REQUIRE(registry.AddTown(town));
	CHECK(registry.GetAffiliation(town).value() == FactionID::Neutral);
}
