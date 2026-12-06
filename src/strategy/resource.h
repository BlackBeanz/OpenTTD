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

} // namespace frontline
#endif
