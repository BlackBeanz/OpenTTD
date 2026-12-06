/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FRONTLINE_FACTION_H
#define FRONTLINE_FACTION_H

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include "resource.h"

namespace frontline {

/** Political identity, independent of OpenTTD company and tile owners. */
enum class FactionID : std::uint16_t {
	Neutral = 0,
	NorthernFederation = 1,
	SouthernRepublic = 2,
};

/** Fixed roster for the first scenario-editor prototype. */
constexpr bool IsPrototypeFaction(FactionID faction)
{
	return faction == FactionID::Neutral || faction == FactionID::NorthernFederation || faction == FactionID::SouthernRepublic;
}

/** Directory selection: zero means all towns, otherwise faction ID plus one. */
constexpr bool MatchesFactionFilter(FactionID faction, int filter)
{
	return filter == 0 || filter == static_cast<int>(faction) + 1;
}

/** Cycle through the fixed roster, including neutral. */
constexpr FactionID NextPrototypeFaction(FactionID faction)
{
	switch (faction) {
		case FactionID::Neutral: return FactionID::NorthernFederation;
		case FactionID::NorthernFederation: return FactionID::SouthernRepublic;
		default: return FactionID::Neutral;
	}
}
/** Political influence uses the nearest town and a bounded Manhattan radius.
 * A neutral nearest town remains neutral; distant land is unclaimed.
 */
inline constexpr uint32_t TERRITORY_RADIUS = 64;
constexpr FactionID TerritoryFromNearest(FactionID nearest, uint32_t distance)
{
	return distance <= TERRITORY_RADIUS ? nearest : FactionID::Neutral;
}

/** Compare political identity, not visual colour, at adjacent land samples. */
constexpr bool IsPoliticalBorder(FactionID a, FactionID b) { return a != b; }

/** Provisional fictional campaign progression: consecutive monthly supply advantage. */
inline constexpr uint8_t FRONT_TRANSITION_MONTHS = 3;

constexpr uint8_t NextFrontTransitionProgress(uint8_t previous, uint8_t own, uint8_t other)
{
	if (own != FRONT_MONTHLY_PACKAGES || other > 1) return 0;
	return previous < FRONT_TRANSITION_MONTHS ? previous + 1 : FRONT_TRANSITION_MONTHS;
}

/** Stable palette index (matches OpenTTD's 16 company colours). */
inline constexpr uint8_t FACTION_COLOUR_COUNT = 16;
inline constexpr uint16_t NO_CAPITAL = 0xFFFF;
constexpr bool ValidFactionColour(uint8_t colour) { return colour < FACTION_COLOUR_COUNT; }
constexpr uint8_t DefaultFactionColour(FactionID id)
{
	if (id == FactionID::NorthernFederation) return 8; // Blue
	if (id == FactionID::SouthernRepublic) return 4; // Red
	return 14; // Grey
}

/** Scenario-owned faction record. Neutral is implicit and never stored. */
struct FactionRecord {
	std::string name;
	uint8_t colour = 14;
	uint16_t capital = NO_CAPITAL;
	Stockpile stockpile{}; ///< Scenario-owned strategic resource balances.
	MonthlyResourceReport last_month{}; ///< Most recently completed economic cycle.
	FactionID front_partner = FactionID::Neutral; ///< Reciprocal partner of an abstract campaign front.
	uint8_t front_supply = FRONT_NOT_EVALUATED; ///< Packages funded in the last completed front month.
	uint8_t front_transition_progress = 0; ///< Consecutive months meeting the transition condition.
};

/** Ordered persistent catalog; town objects remain the affiliation authority. */
class FactionCatalog {
public:
	static constexpr int MAX_FACTIONS = 64;
	static constexpr int MAX_NAME_BYTES = 48;

	static bool ValidName(std::string_view name)
	{
		if (name.empty() || name.size() > MAX_NAME_BYTES || name.front() == ' ' || name.back() == ' ') return false;
		for (unsigned char c : name) {
			if (c < 32 || c == 127) return false;
		}
		return name != "Neutral";
	}

	bool NameAvailable(std::string_view name, FactionID except = FactionID::Neutral) const
	{
		if (!ValidName(name)) return false;
		for (const auto &[id, record] : this->records) {
			if (id != except && record.name == name) return false;
		}
		return true;
	}

	bool Contains(FactionID id) const { return id == FactionID::Neutral || this->records.contains(id); }

	const FactionRecord *Find(FactionID id) const
	{
		auto it = this->records.find(id);
		return it == this->records.end() ? nullptr : &it->second;
	}

	std::optional<FactionID> FreeID() const
	{
		for (int i = 1; i <= MAX_FACTIONS; ++i) {
			auto id = static_cast<FactionID>(i);
			if (!this->Contains(id)) return id;
		}
		return std::nullopt;
	}

	bool Insert(FactionID id, const std::string &name)
	{
		const int number = static_cast<int>(id);
		if (number < 1 || number > MAX_FACTIONS || this->Contains(id) || !this->NameAvailable(name)) return false;
		return this->records.emplace(id, FactionRecord{name, DefaultFactionColour(id), NO_CAPITAL}).second;
	}

	bool Rename(FactionID id, const std::string &name)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || !this->NameAvailable(name, id)) return false;
		it->second.name = name;
		return true;
	}

	bool SetColour(FactionID id, uint8_t colour)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || !ValidFactionColour(colour)) return false;
		it->second.colour = colour;
		return true;
	}

	/** Engine caller validates that a non-sentinel town exists and belongs to this faction. */
	bool SetCapital(FactionID id, uint16_t town)
	{
		auto it = this->records.find(id);
		if (it == this->records.end()) return false;
		it->second.capital = town;
		return true;
	}

	bool ClearCapitalForTown(uint16_t town)
	{
		if (town == NO_CAPITAL) return false;
		bool changed = false;
		for (auto &[id, record] : this->records) {
			if (record.capital == town) {
				record.capital = NO_CAPITAL;
				changed = true;
			}
		}
		return changed;
	}

	bool SetResource(FactionID id, Resource resource, uint32_t amount)
	{
		auto it = this->records.find(id);
		return it != this->records.end() && SetStockpile(it->second.stockpile, resource, amount);
	}

	bool CreditResource(FactionID id, Resource resource, uint32_t amount)
	{
		auto it = this->records.find(id);
		return it != this->records.end() && CreditStockpile(it->second.stockpile, resource, amount);
	}

	/** Record final accepted cargo only, with one abstract resource unit per cargo unit. */
	uint32_t RecordDelivery(FactionID id, std::string_view label, uint32_t accepted)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || accepted == 0) return 0;
		const auto resource = ResourceForCargoLabel(label);
		if (!resource.has_value()) return 0;
		return CreditDelivery(it->second.stockpile, *resource, accepted);
	}

	bool DebitResource(FactionID id, Resource resource, uint32_t amount)
	{
		auto it = this->records.find(id);
		return it != this->records.end() && DebitStockpile(it->second.stockpile, resource, amount);
	}

	bool AdvanceResourceMonth(FactionID id, uint64_t population, const std::array<bool, RESOURCE_COUNT> &available)
	{
		auto it = this->records.find(id);
		if (it == this->records.end()) return false;
		it->second.last_month = RunResourceMonth(it->second.stockpile, population, available);
		return true;
	}

	bool RestoreMonthlyReport(FactionID id, const MonthlyResourceReport &report)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || !ValidMonthlyReport(report)) return false;
		it->second.last_month = report;
		return true;
	}

	/** One abstract front per faction; both sides must be free or already paired. */
	bool CanSetFront(FactionID id, FactionID partner) const
	{
		const auto *a = this->Find(id);
		if (a == nullptr || id == partner) return false;
		if (partner == FactionID::Neutral) return true;
		const auto *b = this->Find(partner);
		return b != nullptr && (a->front_partner == FactionID::Neutral || a->front_partner == partner) &&
			(b->front_partner == FactionID::Neutral || b->front_partner == id);
	}

	bool SetFront(FactionID id, FactionID partner)
	{
		if (!this->CanSetFront(id, partner)) return false;
		auto &a = this->records.at(id);
		if (a.front_partner == partner) return true;
		if (partner == FactionID::Neutral) {
			auto &b = this->records.at(a.front_partner);
			b.front_partner = FactionID::Neutral;
			b.front_supply = FRONT_NOT_EVALUATED;
			b.front_transition_progress = 0;
		} else {
			auto &b = this->records.at(partner);
			b.front_partner = id;
			b.front_supply = FRONT_NOT_EVALUATED;
			b.front_transition_progress = 0;
		}
		a.front_partner = partner;
		a.front_supply = FRONT_NOT_EVALUATED;
		a.front_transition_progress = 0;
		return true;
	}

	/** Restore raw references before all records exist; validate reciprocity after loading. */
	bool RestoreFront(FactionID id, FactionID partner, uint8_t packages)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || id == partner || !ValidFrontSupply(packages)) return false;
		if (partner == FactionID::Neutral && packages != FRONT_NOT_EVALUATED) return false;
		it->second.front_partner = partner;
		it->second.front_supply = packages;
		return true;
	}

	bool RestoreFrontTransitionProgress(FactionID id, uint8_t progress)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || progress > FRONT_TRANSITION_MONTHS) return false;
		it->second.front_transition_progress = progress;
		return true;
	}

	void ResetFrontTransitionProgress(FactionID id)
	{
		auto it = this->records.find(id);
		if (it != this->records.end()) it->second.front_transition_progress = 0;
	}

	bool ValidateFronts() const
	{
		for (const auto &[id, record] : this->records) {
			if (!ValidFrontSupply(record.front_supply) || record.front_transition_progress > FRONT_TRANSITION_MONTHS) return false;
			if (record.front_partner == FactionID::Neutral) {
				if (record.front_supply != FRONT_NOT_EVALUATED || record.front_transition_progress != 0) return false;
				continue;
			}
			const auto *partner = this->Find(record.front_partner);
			if (record.front_partner == id || partner == nullptr || partner->front_partner != id) return false;
			if (record.front_transition_progress != 0 && (record.front_supply != FRONT_MONTHLY_PACKAGES || partner->front_supply > 1)) return false;
		}
		return true;
	}

	/** Each side is charged independently, once per economy month, after civilian production. */
	void AdvanceFrontMonth()
	{
		for (auto &[id, record] : this->records) {
			if (record.front_partner != FactionID::Neutral) record.front_supply = RunFrontMonth(record.stockpile);
		}
		/* Evaluate only after every side has completed its supply accounting. */
		for (auto &[id, record] : this->records) {
			const auto *partner = this->Find(record.front_partner);
			record.front_transition_progress = partner == nullptr ? 0 : NextFrontTransitionProgress(record.front_transition_progress, record.front_supply, partner->front_supply);
		}
	}

	bool RestoreStockpile(FactionID id, const Stockpile &stock)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || !ValidStockpile(stock)) return false;
		it->second.stockpile = stock;
		return true;
	}

	bool Remove(FactionID id)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || !EmptyStockpile(it->second.stockpile) || it->second.front_partner != FactionID::Neutral) return false;
		this->records.erase(it);
		return true;
	}
	const auto &Records() const { return this->records; }

	void Clear()
	{
		this->records.clear();
		this->loaded = false;
	}

	void Reset()
	{
		this->Clear();
		this->Insert(FactionID::NorthernFederation, "Northern Federation");
		this->Insert(FactionID::SouthernRepublic, "Southern Republic");
	}

	void MarkLoaded() { this->loaded = true; }
	bool WasLoaded() const { return this->loaded; }

private:
	std::map<FactionID, FactionRecord> records;
	bool loaded = false; ///< Transient load-integrity marker, not saved.
};

extern FactionCatalog _faction_catalog;

/** Additional political permission; never overrides ordinary ownership and rating checks.
 * Foreign claimed territory can be closed, open, or conditional on local opinion.
 */
enum class ConstructionPolicy : uint8_t { Lenient, Tolerant, Hostile, Permissive };

constexpr bool AllowsPoliticalConstruction(FactionID company, FactionID territory, ConstructionPolicy policy, int rating)
{
	if (company == FactionID::Neutral || territory == FactionID::Neutral || company == territory) return true;
	switch (policy) {
		case ConstructionPolicy::Permissive: return true;
		case ConstructionPolicy::Lenient: return rating >= 200;
		case ConstructionPolicy::Tolerant: return rating >= 400;
		case ConstructionPolicy::Hostile: return false;
	}
	return false;
}

/** Standalone prototype key; the engine adapter must validate live TownIDs. */
enum class TownKey : std::uint16_t {};

/** Ordered, deterministic affiliation registry. No engine or UI dependencies. */
class FactionRegistry {
public:
	bool AddFaction(FactionID faction)
	{
		return faction != FactionID::Neutral && this->factions.insert(faction).second;
	}

	bool AddTown(TownKey town)
	{
		return this->towns.emplace(town, FactionID::Neutral).second;
	}

	bool RemoveTown(TownKey town) { return this->towns.erase(town) != 0; }

	bool SetAffiliation(TownKey town, FactionID faction)
	{
		auto it = this->towns.find(town);
		if (it == this->towns.end()) return false;
		if (faction != FactionID::Neutral && this->factions.count(faction) == 0) return false;
		it->second = faction;
		return true;
	}

	/** Missing town and a neutral town are distinct states. */
	std::optional<FactionID> GetAffiliation(TownKey town) const
	{
		auto it = this->towns.find(town);
		if (it == this->towns.end()) return std::nullopt;
		return it->second;
	}

private:
	std::set<FactionID> factions;
	std::map<TownKey, FactionID> towns;
};

} // namespace frontline

#endif
