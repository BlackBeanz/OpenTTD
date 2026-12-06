/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FRONTLINE_FACTION_H
#define FRONTLINE_FACTION_H

#include <cstdint>
#include <map>
#include <optional>
#include <set>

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
constexpr bool MatchesPrototypeFactionFilter(FactionID faction, int filter)
{
	return filter == 0 || (IsPrototypeFaction(faction) && filter == static_cast<int>(faction) + 1);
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
