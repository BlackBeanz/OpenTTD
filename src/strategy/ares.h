/* SPDX-License-Identifier: GPL-2.0-only */

/** @file ares.h Project Ares tank prototype. */

#ifndef FRONTLINE_ARES_H
#define FRONTLINE_ARES_H

#include <cstdint>

struct RoadVehicle;

namespace frontline {

inline constexpr uint8_t ARES_MAX_HULL = 100;
inline constexpr uint32_t ARES_COMMISSION_EQUIPMENT = 4;

uint8_t RepairAresTank(RoadVehicle &vehicle);
void AdvanceAresCombat();

} // namespace frontline

#endif /* FRONTLINE_ARES_H */
