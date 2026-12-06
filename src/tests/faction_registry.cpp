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

TEST_CASE("Frontline supply - explicit cargo label mapping")
{
	using namespace frontline;
	CHECK(ResourceForCargoLabel("FOOD") == Resource::Food);
	CHECK(ResourceForCargoLabel("OIL_") == Resource::Fuel);
	CHECK(ResourceForCargoLabel("FUEL") == Resource::Fuel);
	CHECK(ResourceForCargoLabel("PETR") == Resource::Fuel);
	CHECK(ResourceForCargoLabel("STEL") == Resource::Steel);
	CHECK(ResourceForCargoLabel("COAL") == Resource::Coal);
	CHECK(ResourceForCargoLabel("BDMT") == Resource::ConstructionMaterials);
	CHECK(ResourceForCargoLabel("GOOD") == Resource::IndustrialSupplies);
	CHECK(ResourceForCargoLabel("ENSP") == Resource::IndustrialSupplies);
	CHECK(ResourceForCargoLabel("MNSP") == Resource::IndustrialSupplies);
	CHECK(ResourceForCargoLabel("EQPT") == Resource::Equipment);
	CHECK_FALSE(ResourceForCargoLabel("PASS").has_value());
	CHECK_FALSE(ResourceForCargoLabel("MAIL").has_value());
	CHECK_FALSE(ResourceForCargoLabel("IORE").has_value());
	CHECK_FALSE(ResourceForCargoLabel("coal").has_value());
	CHECK_FALSE(ResourceForCargoLabel("COALX").has_value());
	CHECK_FALSE(ResourceForCargoLabel("").has_value());
}

TEST_CASE("Frontline supply - accepted delivery credits and faction isolation")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	const auto north = FactionID::NorthernFederation;
	const auto south = FactionID::SouthernRepublic;
	/* Model disjoint shares of a final delivery accepted by two industries and a town. */
	CHECK(catalog.RecordDelivery(north, "COAL", 40) == 40);
	CHECK(catalog.RecordDelivery(south, "COAL", 25) == 25);
	CHECK(catalog.RecordDelivery(north, "COAL", 15) == 15);
	CHECK(catalog.Find(north)->stockpile[static_cast<uint8_t>(Resource::Coal)] == 55);
	CHECK(catalog.Find(south)->stockpile[static_cast<uint8_t>(Resource::Coal)] == 25);
	CHECK(catalog.RecordDelivery(north, "COAL", 0) == 0);
	CHECK(catalog.RecordDelivery(north, "PASS", 20) == 0);
	CHECK(catalog.RecordDelivery(FactionID::Neutral, "COAL", 20) == 0);
	CHECK(catalog.RecordDelivery(FactionID{64}, "COAL", 20) == 0);
	CHECK(catalog.RecordDelivery(south, "STEL", 12) == 12);
	CHECK(catalog.Find(south)->stockpile[static_cast<uint8_t>(Resource::Steel)] == 12);
	CHECK(catalog.Find(north)->stockpile[static_cast<uint8_t>(Resource::Steel)] == 0);
	CHECK(catalog.Find(north)->stockpile[static_cast<uint8_t>(Resource::Coal)] == 55);
}

TEST_CASE("Frontline supply - delivery saturation is independent of packet size")
{
	using namespace frontline;
	Stockpile stock{};
	REQUIRE(SetStockpile(stock, Resource::Coal, MAX_STOCKPILE - 5));
	CHECK(CreditDelivery(stock, Resource::Coal, 20) == 5);
	CHECK(CreditDelivery(stock, Resource::Coal, 100) == 0);
	CHECK(stock[static_cast<uint8_t>(Resource::Coal)] == MAX_STOCKPILE);
	CHECK(CreditDelivery(stock, Resource::End, 1) == 0);
	CHECK(CreditDelivery(stock, Resource::Food, UINT32_MAX) == MAX_STOCKPILE);
	CHECK(ValidStockpile(stock));
	Stockpile split{};
	REQUIRE(SetStockpile(split, Resource::Coal, MAX_STOCKPILE - 5));
	CHECK(CreditDelivery(split, Resource::Coal, 2) == 2);
	CHECK(CreditDelivery(split, Resource::Coal, 18) == 3);
	CHECK(split[static_cast<uint8_t>(Resource::Coal)] == stock[static_cast<uint8_t>(Resource::Coal)]);
}

TEST_CASE("Frontline warehouses - selected strategic resource acceptance")
{
	using namespace frontline;
	CHECK(WarehouseAcceptsLabel(RESOURCE_COUNT, "COAL"));
	CHECK(WarehouseAcceptsLabel(RESOURCE_COUNT, "FOOD"));
	CHECK_FALSE(WarehouseAcceptsLabel(RESOURCE_COUNT, "PASS"));
	CHECK_FALSE(WarehouseAcceptsLabel(RESOURCE_COUNT, "MAIL"));
	const auto coal = static_cast<uint8_t>(Resource::Coal);
	CHECK(WarehouseAcceptsLabel(coal, "COAL"));
	CHECK_FALSE(WarehouseAcceptsLabel(coal, "FOOD"));
	CHECK_FALSE(WarehouseAcceptsLabel(255, "COAL"));
}

TEST_CASE("Frontline warehouses - final cargo allocation is disjoint")
{
	using namespace frontline;
	const auto direct = AllocateFinalDelivery(22, 0, true, false);
	CHECK(direct.warehouse == 22);
	CHECK(direct.town == 0);
	CHECK(direct.Total() == 22);
	const auto overlap = AllocateFinalDelivery(100, 40, true, true);
	CHECK(overlap.industry == 40);
	CHECK(overlap.warehouse == 60);
	CHECK(overlap.town == 0);
	CHECK(overlap.Total() == 100);
	const auto ordinary = AllocateFinalDelivery(100, 40, false, true);
	CHECK(ordinary.industry == 40);
	CHECK(ordinary.warehouse == 0);
	CHECK(ordinary.town == 60);
	CHECK(ordinary.Total() == 100);
	CHECK(AllocateFinalDelivery(100, 40, false, false).Total() == 40);
	CHECK(AllocateFinalDelivery(100, 100, true, true).warehouse == 0);
	CHECK(AllocateFinalDelivery(0, 0, true, true).Total() == 0);
}

TEST_CASE("Frontline economy - civilian consumption and equipment recipe")
{
	using namespace frontline;
	Stockpile stock{20, 10, 8, 10, 7, 6, 0};
	std::array<bool, RESOURCE_COUNT> available{};
	available.fill(true);
	const auto report = RunResourceMonth(stock, 2000, available);
	CHECK(report.completed);
	CHECK(report.demand[0] == 20);
	CHECK(report.demand[1] == 6);
	CHECK(report.demand[2] == 4);
	CHECK(report.demand[3] == 8);
	CHECK(report.demand[5] == 2);
	CHECK(report.consumed == report.demand);
	CHECK(report.equipment_produced == 2);
	const Stockpile expected{0, 4, 4, 2, 7, 4, 2};
	CHECK(stock == expected);
	CHECK(ValidMonthlyReport(report));
}

TEST_CASE("Frontline economy - shortages unavailable cargo and capacity")
{
	using namespace frontline;
	std::array<bool, RESOURCE_COUNT> available{};
	available[static_cast<uint8_t>(Resource::Coal)] = true;
	available[static_cast<uint8_t>(Resource::Fuel)] = true;
	Stockpile stock{9, 2, 5, 1, 0, 10, MAX_STOCKPILE - 1};
	const auto report = RunResourceMonth(stock, 1000, available);
	CHECK(report.demand[0] == 0);
	CHECK(stock[0] == 9);
	CHECK(report.demand[1] == 3);
	CHECK(report.consumed[1] == 2);
	CHECK(report.consumed[3] == 1);
	CHECK(report.equipment_produced == 0);
	CHECK(stock[2] == 5);
	CHECK(stock[5] == 10);
	CHECK(ValidMonthlyReport(report));
	stock[1] = 10;
	const auto capped = RunResourceMonth(stock, 2000, available);
	CHECK(capped.equipment_produced == 1);
	CHECK(stock[6] == MAX_STOCKPILE);
	CHECK(stock[2] == 3);
	CHECK(stock[5] == 9);
	const auto full = RunResourceMonth(stock, 1000, available);
	CHECK(full.equipment_produced == 0);
	CHECK(stock[2] == 3);
	CHECK(stock[5] == 9);
	CHECK(ValidMonthlyReport(full));
	CHECK(PopulationDemand(UINT64_MAX, 100) == MAX_STOCKPILE);
}

TEST_CASE("Frontline economy - isolated cycles and report restoration")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	const auto north = FactionID::NorthernFederation;
	const auto south = FactionID::SouthernRepublic;
	std::array<bool, RESOURCE_COUNT> available{};
	available.fill(true);
	REQUIRE(catalog.SetResource(north, Resource::Coal, 10));
	REQUIRE(catalog.SetResource(south, Resource::Coal, 10));
	CHECK_FALSE(catalog.AdvanceResourceMonth(FactionID::Neutral, 1000, available));
	REQUIRE(catalog.AdvanceResourceMonth(north, 1000, available));
	CHECK(catalog.Find(north)->stockpile[3] == 6);
	CHECK(catalog.Find(south)->stockpile[3] == 10);
	CHECK_FALSE(catalog.Find(south)->last_month.completed);
	REQUIRE(catalog.AdvanceResourceMonth(south, 0, available));
	CHECK(catalog.Find(south)->stockpile[3] == 10);
	CHECK(catalog.Find(south)->last_month.equipment_produced == 0);
	const auto report = catalog.Find(north)->last_month;
	REQUIRE(catalog.RestoreMonthlyReport(south, report));
	CHECK(catalog.Find(south)->last_month.consumed == report.consumed);
	auto invalid = report;
	invalid.consumed[3] = invalid.demand[3] + 1;
	CHECK_FALSE(catalog.RestoreMonthlyReport(south, invalid));
	CHECK(catalog.Find(south)->last_month.consumed == report.consumed);
	catalog.Reset();
	CHECK_FALSE(catalog.Find(north)->last_month.completed);
}

TEST_CASE("Frontline fronts - reciprocal pairing and lifecycle")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	const auto a = FactionID::NorthernFederation;
	const auto b = FactionID::SouthernRepublic;
	const auto c = FactionID{3};
	REQUIRE(catalog.Insert(c, "Third State"));
	CHECK_FALSE(catalog.SetFront(a, a));
	CHECK_FALSE(catalog.SetFront(a, FactionID{64}));
	CHECK_FALSE(catalog.SetFront(FactionID::Neutral, a));
	REQUIRE(catalog.SetFront(a, b));
	CHECK(catalog.Find(a)->front_partner == b);
	CHECK(catalog.Find(b)->front_partner == a);
	CHECK(catalog.ValidateFronts());
	CHECK_FALSE(catalog.SetFront(a, c));
	CHECK_FALSE(catalog.SetFront(c, b));
	CHECK_FALSE(catalog.Remove(b));
	REQUIRE(catalog.SetFront(b, FactionID::Neutral));
	CHECK(catalog.Find(a)->front_partner == FactionID::Neutral);
	CHECK(catalog.Find(b)->front_partner == FactionID::Neutral);
	CHECK(catalog.Find(a)->front_supply == FRONT_NOT_EVALUATED);
	REQUIRE(catalog.Remove(b));
	REQUIRE(catalog.SetFront(a, c));
	CHECK(catalog.ValidateFronts());
	catalog.Reset();
	CHECK(catalog.Find(a)->front_partner == FactionID::Neutral);
}

TEST_CASE("Frontline fronts - bounded monthly supply and isolation")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	const auto a = FactionID::NorthernFederation;
	const auto b = FactionID::SouthernRepublic;
	const auto c = FactionID{3};
	REQUIRE(catalog.Insert(c, "Third State"));
	const Stockpile full{9, 10, 8, 7, 6, 10, 10};
	const Stockpile limited{9, 1, 8, 7, 6, 10, 10};
	REQUIRE(catalog.RestoreStockpile(a, full));
	REQUIRE(catalog.RestoreStockpile(b, limited));
	REQUIRE(catalog.RestoreStockpile(c, full));
	REQUIRE(catalog.SetFront(a, b));
	CHECK(catalog.Find(a)->front_supply == FRONT_NOT_EVALUATED);
	catalog.AdvanceFrontMonth();
	CHECK(catalog.Find(a)->front_supply == FRONT_MONTHLY_PACKAGES);
	CHECK(catalog.Find(b)->front_supply == 1);
	CHECK(catalog.Find(a)->stockpile[1] == 6);
	CHECK(catalog.Find(a)->stockpile[5] == 6);
	CHECK(catalog.Find(a)->stockpile[6] == 6);
	CHECK(catalog.Find(a)->stockpile[0] == 9);
	CHECK(catalog.Find(b)->stockpile[1] == 0);
	CHECK(catalog.Find(b)->stockpile[5] == 9);
	CHECK(catalog.Find(b)->stockpile[6] == 9);
	CHECK(catalog.Find(c)->stockpile == full);
	CHECK(catalog.Find(c)->front_supply == FRONT_NOT_EVALUATED);
	REQUIRE(catalog.SetFront(a, b)); // Selecting the same front preserves history.
	CHECK(catalog.Find(a)->front_supply == FRONT_MONTHLY_PACKAGES);
	catalog.AdvanceFrontMonth();
	CHECK(catalog.Find(b)->front_supply == 0);
	CHECK(catalog.Find(b)->stockpile[5] == 9);
	CHECK(catalog.Find(b)->stockpile[6] == 9);
	CHECK(catalog.ValidateFronts());
}

TEST_CASE("Frontline fronts - saved references and report validation")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	const auto a = FactionID::NorthernFederation;
	const auto b = FactionID::SouthernRepublic;
	CHECK_FALSE(catalog.RestoreFront(a, a, 0));
	CHECK_FALSE(catalog.RestoreFront(a, b, FRONT_MONTHLY_PACKAGES + 1));
	CHECK_FALSE(catalog.RestoreFront(a, FactionID::Neutral, 0));
	REQUIRE(catalog.RestoreFront(a, b, 3));
	CHECK_FALSE(catalog.ValidateFronts());
	REQUIRE(catalog.RestoreFront(b, a, 1));
	CHECK(catalog.ValidateFronts());
	CHECK(catalog.Find(a)->front_supply == 3);
	REQUIRE(catalog.RestoreFront(b, FactionID{64}, 0));
	CHECK_FALSE(catalog.ValidateFronts());
}

TEST_CASE("Frontline companies - political construction and local opinion")
{
	using namespace frontline;
	const auto north = FactionID::NorthernFederation;
	const auto south = FactionID::SouthernRepublic;
	for (const auto policy : {ConstructionPolicy::Lenient, ConstructionPolicy::Tolerant, ConstructionPolicy::Hostile, ConstructionPolicy::Permissive}) {
		CHECK(AllowsPoliticalConstruction(north, north, policy, -1000));
		CHECK(AllowsPoliticalConstruction(north, FactionID::Neutral, policy, -1000));
		CHECK(AllowsPoliticalConstruction(FactionID::Neutral, south, policy, -1000));
	}
	CHECK_FALSE(AllowsPoliticalConstruction(north, south, ConstructionPolicy::Hostile, 1000));
	CHECK(AllowsPoliticalConstruction(north, south, ConstructionPolicy::Permissive, -1000));
	CHECK_FALSE(AllowsPoliticalConstruction(north, south, ConstructionPolicy::Lenient, 199));
	CHECK(AllowsPoliticalConstruction(north, south, ConstructionPolicy::Lenient, 200));
	CHECK_FALSE(AllowsPoliticalConstruction(north, south, ConstructionPolicy::Tolerant, 399));
	CHECK(AllowsPoliticalConstruction(north, south, ConstructionPolicy::Tolerant, 400));
	CHECK_FALSE(AllowsPoliticalConstruction(north, south, static_cast<ConstructionPolicy>(255), 1000));
}

TEST_CASE("Frontline transitions - sustained monthly advantage")
{
	using namespace frontline;
	CHECK(NextFrontTransitionProgress(0, 4, 0) == 1);
	CHECK(NextFrontTransitionProgress(1, 4, 1) == 2);
	CHECK(NextFrontTransitionProgress(2, 4, 0) == FRONT_TRANSITION_MONTHS);
	CHECK(NextFrontTransitionProgress(FRONT_TRANSITION_MONTHS, 4, 0) == FRONT_TRANSITION_MONTHS);
	CHECK(NextFrontTransitionProgress(2, 4, 2) == 0);
	CHECK(NextFrontTransitionProgress(2, 3, 0) == 0);
	CHECK(NextFrontTransitionProgress(2, 4, 4) == 0);
	CHECK(NextFrontTransitionProgress(2, 0, 4) == 0);
	CHECK(NextFrontTransitionProgress(2, FRONT_NOT_EVALUATED, 0) == 0);
	CHECK(NextFrontTransitionProgress(2, 4, FRONT_NOT_EVALUATED) == 0);
}

TEST_CASE("Frontline transitions - faction isolation, persistence and reset")
{
	using namespace frontline;
	FactionCatalog catalog;
	catalog.Reset();
	const auto north = FactionID::NorthernFederation;
	const auto south = FactionID::SouthernRepublic;
	const auto third = FactionID{3};
	REQUIRE(catalog.Insert(third, "Third State"));
	REQUIRE(catalog.SetFront(north, south));
	const Stockpile funded{0, 100, 0, 0, 0, 100, 100};
	REQUIRE(catalog.RestoreStockpile(north, funded));
	REQUIRE(catalog.RestoreStockpile(third, funded));
	for (uint8_t month = 1; month <= FRONT_TRANSITION_MONTHS; ++month) {
		catalog.AdvanceFrontMonth();
		CHECK(catalog.Find(north)->front_transition_progress == month);
		CHECK(catalog.Find(south)->front_transition_progress == 0);
		CHECK(catalog.Find(third)->front_transition_progress == 0);
	}
	CHECK(catalog.ValidateFronts());
	catalog.ResetFrontTransitionProgress(north);
	CHECK(catalog.Find(north)->front_transition_progress == 0);
	REQUIRE(catalog.RestoreFrontTransitionProgress(north, 2));
	CHECK(catalog.ValidateFronts());
	CHECK_FALSE(catalog.RestoreFrontTransitionProgress(north, FRONT_TRANSITION_MONTHS + 1));
	REQUIRE(catalog.RestoreFrontTransitionProgress(south, 1));
	CHECK_FALSE(catalog.ValidateFronts());
	catalog.ResetFrontTransitionProgress(south);
	REQUIRE(catalog.RestoreStockpile(south, funded));
	catalog.AdvanceFrontMonth();
	CHECK(catalog.Find(north)->front_transition_progress == 0);
	CHECK(catalog.Find(south)->front_transition_progress == 0);
	REQUIRE(catalog.SetFront(north, FactionID::Neutral));
	CHECK(catalog.ValidateFronts());
	CHECK(catalog.Find(north)->front_transition_progress == 0);
	CHECK(catalog.Find(south)->front_transition_progress == 0);
	REQUIRE(catalog.RestoreFrontTransitionProgress(third, 1));
	CHECK_FALSE(catalog.ValidateFronts());
}
