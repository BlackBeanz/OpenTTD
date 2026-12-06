/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FRONTLINE_RESOURCE_H
#define FRONTLINE_RESOURCE_H

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace frontline {

/** Stable serialized resource slots; append new kinds rather than reordering. */
enum class Resource : uint8_t {
	Food, Fuel, Steel, Coal, ConstructionMaterials, IndustrialSupplies, Equipment, End,
};
inline constexpr uint8_t RESOURCE_COUNT = static_cast<uint8_t>(Resource::End);
inline constexpr uint32_t MAX_STOCKPILE = 1000000000;
using Stockpile = std::array<uint32_t, RESOURCE_COUNT>;

constexpr bool ValidResource(Resource resource)
{
	return static_cast<uint8_t>(resource) < RESOURCE_COUNT;
}

constexpr bool ValidStockpile(const Stockpile &stock)
{
	for (uint32_t value : stock) {
		if (value > MAX_STOCKPILE) return false;
	}
	return true;
}

constexpr bool EmptyStockpile(const Stockpile &stock)
{
	for (uint32_t value : stock) {
		if (value != 0) return false;
	}
	return true;
}

/** Parse only unsigned decimal quantities, checking bounds before multiplication. */
constexpr std::optional<uint32_t> ParseStockpileAmount(std::string_view text)
{
	if (text.empty()) return std::nullopt;
	uint32_t value = 0;
	for (char c : text) {
		if (c < '0' || c > '9') return std::nullopt;
		const uint32_t digit = static_cast<uint32_t>(c - '0');
		if (value > (MAX_STOCKPILE - digit) / 10) return std::nullopt;
		value = value * 10 + digit;
	}
	return value;
}

/** Explicit cargo-label whitelist. Labels are case-sensitive, independent of cargo slot or display name.
 * Oil and goods are provisional abstract fuel and industrial-supply proxies.
 */
constexpr std::optional<Resource> ResourceForCargoLabel(std::string_view label)
{
	if (label == "FOOD") return Resource::Food;
	if (label == "OIL_" || label == "FUEL" || label == "PETR") return Resource::Fuel;
	if (label == "STEL") return Resource::Steel;
	if (label == "COAL") return Resource::Coal;
	if (label == "BDMT") return Resource::ConstructionMaterials;
	if (label == "GOOD" || label == "ENSP" || label == "MNSP") return Resource::IndustrialSupplies;
	if (label == "EQPT") return Resource::Equipment;
	return std::nullopt;
}

/** RESOURCE_COUNT means all mapped strategic resources; other valid values select one. */
constexpr bool WarehouseAcceptsLabel(uint8_t selection, std::string_view label)
{
	const auto resource = ResourceForCargoLabel(label);
	return resource.has_value() && (selection == RESOURCE_COUNT || selection == static_cast<uint8_t>(*resource));
}

/** Split final cargo exactly once. The engine supplies the quantity already accepted by industry. */
struct DeliveryAllocation {
	uint32_t industry;
	uint32_t warehouse;
	uint32_t town;
	constexpr uint32_t Total() const { return industry + warehouse + town; }
};

constexpr DeliveryAllocation AllocateFinalDelivery(uint32_t delivered, uint32_t accepted_industry, bool warehouse_accepts, bool town_accepts)
{
	const uint32_t industry = accepted_industry < delivered ? accepted_industry : delivered;
	const uint32_t remaining = delivered - industry;
	return {industry, warehouse_accepts ? remaining : 0, !warehouse_accepts && town_accepts ? remaining : 0};
}

/** Delivery credits saturate at capacity; return the quantity actually credited. */
constexpr uint32_t CreditDelivery(Stockpile &stock, Resource resource, uint32_t accepted)
{
	if (!ValidResource(resource)) return 0;
	auto &value = stock[static_cast<uint8_t>(resource)];
	if (value >= MAX_STOCKPILE) return 0;
	const uint32_t available = MAX_STOCKPILE - value;
	const uint32_t credited = accepted < available ? accepted : available;
	value += credited;
	return credited;
}

/** Transactions are all-or-nothing; overflow and underflow leave balances unchanged. */
constexpr bool SetStockpile(Stockpile &stock, Resource resource, uint32_t amount)
{
	if (!ValidResource(resource) || amount > MAX_STOCKPILE) return false;
	stock[static_cast<uint8_t>(resource)] = amount;
	return true;
}

constexpr bool CreditStockpile(Stockpile &stock, Resource resource, uint32_t amount)
{
	if (!ValidResource(resource)) return false;
	auto &value = stock[static_cast<uint8_t>(resource)];
	if (value > MAX_STOCKPILE || amount > MAX_STOCKPILE - value) return false;
	value += amount;
	return true;
}

constexpr bool DebitStockpile(Stockpile &stock, Resource resource, uint32_t amount)
{
	if (!ValidResource(resource)) return false;
	auto &value = stock[static_cast<uint8_t>(resource)];
	if (value > MAX_STOCKPILE || amount > value) return false;
	value -= amount;
	return true;
}

/** Last completed economy month, including civilian and production inputs. */
struct MonthlyResourceReport {
	Stockpile demand{};
	Stockpile consumed{};
	uint32_t equipment_produced = 0;
	bool completed = false;
};

constexpr uint32_t PopulationDemand(uint64_t population, uint32_t people_per_unit)
{
	const uint64_t amount = population / people_per_unit + (population % people_per_unit != 0);
	return amount > MAX_STOCKPILE ? MAX_STOCKPILE : static_cast<uint32_t>(amount);
}

constexpr uint32_t ConsumeUpTo(Stockpile &stock, Resource resource, uint32_t demand)
{
	const auto i = static_cast<uint8_t>(resource);
	const uint32_t used = demand < stock[i] ? demand : stock[i];
	stock[i] -= used;
	return used;
}

/** Civilian demand precedes equipment production; whole batches only. */
constexpr MonthlyResourceReport RunResourceMonth(Stockpile &stock, uint64_t population, const std::array<bool, RESOURCE_COUNT> &available)
{
	MonthlyResourceReport report{};
	report.completed = true;
	const auto civilian = [&](Resource resource, uint32_t ratio) {
		const auto i = static_cast<uint8_t>(resource);
		if (!available[i]) return;
		report.demand[i] = PopulationDemand(population, ratio);
		report.consumed[i] = ConsumeUpTo(stock, resource, report.demand[i]);
	};
	civilian(Resource::Food, 100);
	civilian(Resource::Fuel, 500);
	civilian(Resource::Coal, 250);

	constexpr auto fuel = static_cast<uint8_t>(Resource::Fuel);
	constexpr auto steel = static_cast<uint8_t>(Resource::Steel);
	constexpr auto supplies = static_cast<uint8_t>(Resource::IndustrialSupplies);
	constexpr auto equipment = static_cast<uint8_t>(Resource::Equipment);
	/* A production target is limited by population, recipe inputs, and output headroom. */
	const uint32_t target = PopulationDemand(population, 1000);
	uint32_t batches = target;
	const auto limit = [&](uint32_t bound) { if (bound < batches) batches = bound; };
	limit(stock[steel] / 2);
	limit(stock[supplies]);
	limit(stock[fuel]);
	limit(MAX_STOCKPILE - stock[equipment]);
	report.demand[steel] = target > MAX_STOCKPILE / 2 ? MAX_STOCKPILE : target * 2;
	report.demand[supplies] = target;
	const uint64_t fuel_demand = static_cast<uint64_t>(report.demand[fuel]) + target;
	report.demand[fuel] = fuel_demand > MAX_STOCKPILE ? MAX_STOCKPILE : static_cast<uint32_t>(fuel_demand);
	stock[steel] -= batches * 2;
	stock[supplies] -= batches;
	stock[fuel] -= batches;
	stock[equipment] += batches;
	report.consumed[steel] = batches * 2;
	report.consumed[supplies] = batches;
	report.consumed[fuel] += batches;
	report.equipment_produced = batches;
	return report;
}

constexpr bool ValidMonthlyReport(const MonthlyResourceReport &report)
{
	if (!ValidStockpile(report.demand) || !ValidStockpile(report.consumed) || report.equipment_produced > MAX_STOCKPILE) return false;
	for (uint8_t i = 0; i < RESOURCE_COUNT; ++i) {
		if (report.consumed[i] > report.demand[i]) return false;
	}
	return report.completed || (EmptyStockpile(report.demand) && EmptyStockpile(report.consumed) && report.equipment_produced == 0);
}

/** Fictional campaign supply score, independent of physical combat or vehicle simulation. */
inline constexpr uint8_t FRONT_MONTHLY_PACKAGES = 4;
inline constexpr uint8_t FRONT_NOT_EVALUATED = 255;

constexpr uint8_t RunFrontMonth(Stockpile &stock)
{
	constexpr auto fuel = static_cast<uint8_t>(Resource::Fuel);
	constexpr auto supplies = static_cast<uint8_t>(Resource::IndustrialSupplies);
	constexpr auto equipment = static_cast<uint8_t>(Resource::Equipment);
	uint32_t packages = FRONT_MONTHLY_PACKAGES;
	for (auto index : std::array{fuel, supplies, equipment}) {
		if (stock[index] < packages) packages = stock[index];
	}
	stock[fuel] -= packages;
	stock[supplies] -= packages;
	stock[equipment] -= packages;
	return static_cast<uint8_t>(packages);
}

constexpr bool ValidFrontSupply(uint8_t packages)
{
	return packages <= FRONT_MONTHLY_PACKAGES || packages == FRONT_NOT_EVALUATED;
}

} // namespace frontline
#endif
