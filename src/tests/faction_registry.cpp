/* SPDX-License-Identifier: GPL-2.0-only */

/** @file faction_registry.cpp Test the standalone strategic affiliation registry. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../strategy/faction.h"
#include "../core/format.hpp"

#include "../safeguards.h"

TEST_CASE("Frontline faction registry - prototype roster")
{
	using namespace frontline;
	CHECK(IsPrototypeFaction(FactionID::Neutral));
	CHECK(IsPrototypeFaction(FactionID::NorthernFederation));
	CHECK(IsPrototypeFaction(FactionID::SouthernRepublic));
	CHECK_FALSE(IsPrototypeFaction(FactionID{3}));
	CHECK_FALSE(IsPrototypeFaction(FactionID{65535}));
	CHECK(NextPrototypeFaction(FactionID::Neutral) == FactionID::NorthernFederation);
	CHECK(NextPrototypeFaction(FactionID::NorthernFederation) == FactionID::SouthernRepublic);
	CHECK(NextPrototypeFaction(FactionID::SouthernRepublic) == FactionID::Neutral);
}

TEST_CASE("Frontline faction registry - directory filtering")
{
	using namespace frontline;
	CHECK(MatchesFactionFilter(FactionID::Neutral, 0));
	CHECK(MatchesFactionFilter(FactionID::NorthernFederation, 0));
	CHECK(MatchesFactionFilter(FactionID::SouthernRepublic, 0));
	CHECK(MatchesFactionFilter(FactionID::Neutral, 1));
	CHECK(MatchesFactionFilter(FactionID::NorthernFederation, 2));
	CHECK(MatchesFactionFilter(FactionID::SouthernRepublic, 3));
	CHECK_FALSE(MatchesFactionFilter(FactionID::Neutral, 2));
	CHECK_FALSE(MatchesFactionFilter(FactionID::NorthernFederation, 3));
	CHECK_FALSE(MatchesFactionFilter(FactionID::SouthernRepublic, 1));
	CHECK(MatchesFactionFilter(FactionID{3}, 4));
	CHECK(MatchesFactionFilter(FactionID{64}, 65));
	CHECK_FALSE(MatchesFactionFilter(FactionID::Neutral, -1));
}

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

TEST_CASE("Frontline dynamic catalog - validation and lifecycle")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	CHECK(catalog.Contains(FactionID::Neutral));
	CHECK(catalog.Find(FactionID::Neutral) == nullptr);
	REQUIRE(catalog.Find(FactionID::NorthernFederation) != nullptr);
	CHECK(catalog.Find(FactionID::NorthernFederation)->name == "Northern Federation");
	CHECK(catalog.FreeID() == FactionID{3});
	CHECK_FALSE(catalog.Insert(FactionID::Neutral, "Invalid"));
	CHECK_FALSE(catalog.Insert(FactionID{65}, "Invalid"));
	CHECK_FALSE(catalog.Insert(FactionID{3}, ""));
	CHECK_FALSE(catalog.Insert(FactionID{3}, "Neutral"));
	CHECK_FALSE(catalog.Insert(FactionID{3}, " Northern"));
	CHECK_FALSE(catalog.Insert(FactionID{3}, "Northern Federation"));
	REQUIRE(catalog.Insert(FactionID{3}, "Western Union"));
	CHECK(catalog.Contains(FactionID{3}));
	CHECK_FALSE(catalog.Rename(FactionID{3}, "Southern Republic"));
	CHECK_FALSE(catalog.Rename(FactionID::Neutral, "New Neutral"));
	CHECK(catalog.Rename(FactionID{3}, "Western Alliance"));
	REQUIRE(catalog.Find(FactionID{3}) != nullptr);
	CHECK(catalog.Find(FactionID{3})->name == "Western Alliance");
	CHECK(catalog.Remove(FactionID{3}));
	CHECK_FALSE(catalog.Contains(FactionID{3}));
	CHECK(catalog.FreeID() == FactionID{3});
	CHECK_FALSE(catalog.Remove(FactionID::Neutral));
	catalog.MarkLoaded();
	CHECK(catalog.WasLoaded());
	catalog.Reset();
	CHECK_FALSE(catalog.WasLoaded());
	CHECK(catalog.Records().size() == 2);
}

TEST_CASE("Frontline dynamic catalog - bounded capacity")
{
	using namespace frontline;
	FactionCatalog catalog;
	for (int i = 1; i <= FactionCatalog::MAX_FACTIONS; ++i) {
		REQUIRE(catalog.FreeID() == static_cast<FactionID>(i));
		REQUIRE(catalog.Insert(static_cast<FactionID>(i), fmt::format("Faction {}", i)));
	}
	CHECK_FALSE(catalog.FreeID().has_value());
	CHECK(catalog.Records().size() == FactionCatalog::MAX_FACTIONS);
	catalog.Clear();
	CHECK(catalog.Records().empty());
	CHECK(catalog.Contains(FactionID::Neutral));
	CHECK(catalog.FreeID() == FactionID{1});
}

TEST_CASE("Frontline faction identity - colour and capital defaults")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	REQUIRE(catalog.Find(FactionID::NorthernFederation) != nullptr);
	REQUIRE(catalog.Find(FactionID::SouthernRepublic) != nullptr);
	CHECK(catalog.Find(FactionID::NorthernFederation)->colour == 8);
	CHECK(catalog.Find(FactionID::SouthernRepublic)->colour == 4);
	CHECK(catalog.Find(FactionID::NorthernFederation)->capital == NO_CAPITAL);
	REQUIRE(catalog.Insert(FactionID{3}, "Western Union"));
	CHECK(catalog.Find(FactionID{3})->colour == 14);
	CHECK(catalog.Find(FactionID{3})->capital == NO_CAPITAL);
	CHECK_FALSE(catalog.SetColour(FactionID::Neutral, 3));
	CHECK_FALSE(catalog.SetColour(FactionID{3}, FACTION_COLOUR_COUNT));
	REQUIRE(catalog.SetColour(FactionID{3}, 11));
	CHECK(catalog.Find(FactionID{3})->colour == 11);
	REQUIRE(catalog.Rename(FactionID{3}, "Western Alliance"));
	CHECK(catalog.Find(FactionID{3})->colour == 11);
}

TEST_CASE("Frontline faction identity - capital lifecycle")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	CHECK_FALSE(catalog.SetCapital(FactionID::Neutral, 12));
	CHECK_FALSE(catalog.SetCapital(FactionID{3}, 12));
	REQUIRE(catalog.SetCapital(FactionID::NorthernFederation, 0));
	CHECK(catalog.Find(FactionID::NorthernFederation)->capital == 0);
	REQUIRE(catalog.SetCapital(FactionID::NorthernFederation, 12));
	REQUIRE(catalog.SetCapital(FactionID::SouthernRepublic, 15));
	CHECK_FALSE(catalog.ClearCapitalForTown(0));
	CHECK_FALSE(catalog.ClearCapitalForTown(NO_CAPITAL));
	CHECK(catalog.ClearCapitalForTown(12));
	CHECK(catalog.Find(FactionID::NorthernFederation)->capital == NO_CAPITAL);
	CHECK(catalog.Find(FactionID::SouthernRepublic)->capital == 15);
	REQUIRE(catalog.SetCapital(FactionID::SouthernRepublic, NO_CAPITAL));
	CHECK(catalog.Find(FactionID::SouthernRepublic)->capital == NO_CAPITAL);
	catalog.Reset();
	CHECK(catalog.Find(FactionID::NorthernFederation)->capital == NO_CAPITAL);
}

TEST_CASE("Frontline political territory - bounded nearest-town influence")
{
	using namespace frontline;
	CHECK(TerritoryFromNearest(FactionID::NorthernFederation, 0) == FactionID::NorthernFederation);
	CHECK(TerritoryFromNearest(FactionID::SouthernRepublic, TERRITORY_RADIUS) == FactionID::SouthernRepublic);
	CHECK(TerritoryFromNearest(FactionID{64}, 12) == FactionID{64});
	CHECK(TerritoryFromNearest(FactionID{64}, TERRITORY_RADIUS + 1) == FactionID::Neutral);
	CHECK(TerritoryFromNearest(FactionID::Neutral, 0) == FactionID::Neutral);
	CHECK(TerritoryFromNearest(FactionID::Neutral, TERRITORY_RADIUS) == FactionID::Neutral);
}

TEST_CASE("Frontline political territory - borders use faction identity")
{
	using namespace frontline;
	CHECK_FALSE(IsPoliticalBorder(FactionID::Neutral, FactionID::Neutral));
	CHECK_FALSE(IsPoliticalBorder(FactionID{3}, FactionID{3}));
	CHECK(IsPoliticalBorder(FactionID{3}, FactionID::Neutral));
	CHECK(IsPoliticalBorder(FactionID::Neutral, FactionID{3}));
	CHECK(IsPoliticalBorder(FactionID{3}, FactionID{4}));
}

TEST_CASE("Frontline stockpiles - bounded resource accounting")
{
	using namespace frontline;
	Stockpile stock{};
	CHECK(EmptyStockpile(stock));
	CHECK(ValidStockpile(stock));
	REQUIRE(CreditStockpile(stock, Resource::Food, 100));
	CHECK_FALSE(EmptyStockpile(stock));
	CHECK(stock[0] == 100);
	REQUIRE(DebitStockpile(stock, Resource::Food, 40));
	CHECK(stock[0] == 60);
	CHECK_FALSE(DebitStockpile(stock, Resource::Food, 61));
	CHECK(stock[0] == 60);
	REQUIRE(SetStockpile(stock, Resource::Food, MAX_STOCKPILE));
	CHECK_FALSE(CreditStockpile(stock, Resource::Food, 1));
	CHECK_FALSE(SetStockpile(stock, Resource::Food, MAX_STOCKPILE + 1));
	CHECK(stock[0] == MAX_STOCKPILE);
	CHECK_FALSE(SetStockpile(stock, Resource::End, 1));
	CHECK_FALSE(CreditStockpile(stock, Resource{255}, 1));
	CHECK_FALSE(DebitStockpile(stock, Resource::End, 0));
	CHECK(stock[1] == 0);
	REQUIRE(DebitStockpile(stock, Resource::Food, MAX_STOCKPILE));
	CHECK(EmptyStockpile(stock));
}

TEST_CASE("Frontline stockpiles - strict quantity parsing")
{
	using namespace frontline;
	CHECK(ParseStockpileAmount("0") == 0);
	CHECK(ParseStockpileAmount("0005") == 5);
	CHECK(ParseStockpileAmount("1000000000") == MAX_STOCKPILE);
	CHECK_FALSE(ParseStockpileAmount("").has_value());
	CHECK_FALSE(ParseStockpileAmount("-1").has_value());
	CHECK_FALSE(ParseStockpileAmount("1.5").has_value());
	CHECK_FALSE(ParseStockpileAmount("1,000").has_value());
	CHECK_FALSE(ParseStockpileAmount("1000000001").has_value());
	CHECK_FALSE(ParseStockpileAmount("9999999999999999999999").has_value());
}

TEST_CASE("Frontline stockpiles - faction isolation and lifecycle")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	const auto north = FactionID::NorthernFederation;
	const auto south = FactionID::SouthernRepublic;
	CHECK(EmptyStockpile(catalog.Find(north)->stockpile));
	CHECK_FALSE(catalog.CreditResource(FactionID::Neutral, Resource::Fuel, 10));
	CHECK_FALSE(catalog.SetResource(FactionID{64}, Resource::Food, 10));
	REQUIRE(catalog.CreditResource(north, Resource::Fuel, 500));
	REQUIRE(catalog.DebitResource(north, Resource::Fuel, 100));
	CHECK(catalog.Find(north)->stockpile[1] == 400);
	CHECK(catalog.Find(south)->stockpile[1] == 0);
	CHECK_FALSE(catalog.Remove(north));
	Stockpile saved = catalog.Find(north)->stockpile;
	saved[6] = 200;
	REQUIRE(catalog.RestoreStockpile(south, saved));
	CHECK(catalog.Find(south)->stockpile == saved);
	saved[0] = MAX_STOCKPILE + 1;
	CHECK_FALSE(catalog.RestoreStockpile(south, saved));
	CHECK(catalog.Find(south)->stockpile[0] == 0);
	REQUIRE(catalog.SetResource(north, Resource::Fuel, 0));
	REQUIRE(catalog.Remove(north));
	REQUIRE(catalog.Insert(north, "New Northern State"));
	CHECK(EmptyStockpile(catalog.Find(north)->stockpile));
	catalog.Reset();
	CHECK(EmptyStockpile(catalog.Find(south)->stockpile));
}
