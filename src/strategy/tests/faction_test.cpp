/* SPDX-License-Identifier: GPL-2.0-only */
#include "faction.h"
#include <cassert>

int main()
{
	using namespace frontline;
	FactionRegistry registry;
	constexpr FactionID a{1}, b{2}, unknown{3};
	constexpr TownKey town{10}, missing{11};
	assert(!registry.AddFaction(FactionID::Neutral));
	assert(registry.AddFaction(a));
	assert(!registry.AddFaction(a));
	assert(registry.AddFaction(b));
	assert(!registry.GetAffiliation(town).has_value());
	assert(registry.AddTown(town));
	assert(!registry.AddTown(town));
	assert(registry.GetAffiliation(town) == FactionID::Neutral);
	assert(!registry.SetAffiliation(missing, a));
	assert(!registry.SetAffiliation(town, unknown));
	assert(registry.GetAffiliation(town) == FactionID::Neutral);
	assert(registry.SetAffiliation(town, a));
	assert(registry.GetAffiliation(town) == a);
	assert(!registry.AddTown(town));
	assert(registry.GetAffiliation(town) == a);
	assert(registry.SetAffiliation(town, b));
	assert(registry.GetAffiliation(town) == b);
	assert(registry.SetAffiliation(town, FactionID::Neutral));
	assert(registry.SetAffiliation(town, a));
	assert(registry.RemoveTown(town));
	assert(!registry.RemoveTown(town));
	assert(!registry.GetAffiliation(town).has_value());
	assert(registry.AddTown(town));
	assert(registry.GetAffiliation(town) == FactionID::Neutral);
}
