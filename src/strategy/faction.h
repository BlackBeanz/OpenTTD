/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FRONTLINE_FACTION_H
#define FRONTLINE_FACTION_H

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>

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
/** Scenario-owned faction record. Neutral is implicit and never stored. */
struct FactionRecord {
	std::string name;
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
		return this->records.emplace(id, FactionRecord{name}).second;
	}

	bool Rename(FactionID id, const std::string &name)
	{
		auto it = this->records.find(id);
		if (it == this->records.end() || !this->NameAvailable(name, id)) return false;
		it->second.name = name;
		return true;
	}

	bool Remove(FactionID id) { return this->records.erase(id) != 0; }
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
