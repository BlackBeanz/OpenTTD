/* SPDX-License-Identifier: GPL-2.0-only */
/* A bounded, opt-in experiment: connect affiliated towns to the capital road network.
 * Uses ordinary paid road commands, no demolition of buildings, no terrain alteration,
 * and no bridges or tunnels. Existing roads are preferred to new construction. */
class FrontlineRoadNetworkAI extends AIController {
	faction = 0;
	capital = -1;
	anchors = null;
	blocked = null;
	service = null;
	retained_services = null;
	freight = null;
	freight_routes = null;
	freight_next_tick = 0;

	function Save() {
		return { faction = this.faction, capital = this.capital, anchors = this.anchors == null ? {} : this.anchors, service = this.service, retained_services = this.retained_services == null ? [] : this.retained_services, freight = this.freight, freight_routes = this.freight_routes == null ? [] : this.freight_routes };
	}

	function Load(version, data) {
		if ("faction" in data && "capital" in data && "anchors" in data &&
				typeof data.faction == "integer" && typeof data.capital == "integer" && typeof data.anchors == "table") {
			this.faction = data.faction;
			this.capital = data.capital;
			this.anchors = data.anchors;
		}
		if ("service" in data && typeof data.service == "table") this.service = data.service;
		if ("retained_services" in data && typeof data.retained_services == "array") this.retained_services = data.retained_services;
		if ("freight" in data && typeof data.freight == "table") this.freight = data.freight;
		if ("freight_routes" in data && typeof data.freight_routes == "array") this.freight_routes = data.freight_routes;
	}

	function Offset(tile, dx, dy) {
		local x = AIMap.GetTileX(tile) + dx;
		local y = AIMap.GetTileY(tile) + dy;
		if (x < 0 || y < 0 || x >= AIMap.GetMapSizeX() - 1 || y >= AIMap.GetMapSizeY() - 1) return AIMap.TILE_INVALID;
		local t = AIMap.GetTileIndex(x, y);
		return AIMap.IsValidTile(t) ? t : AIMap.TILE_INVALID;
	}

	function IsRoad(tile) {
		return AIMap.IsValidTile(tile) && AIRoad.IsRoadTile(tile) && AIRoad.HasRoadType(tile, AIRoad.ROADTYPE_ROAD);
	}

	function FindAnchor(centre) {
		for (local radius = 0; radius <= 8; radius++) {
			for (local dx = -radius; dx <= radius; dx++) {
				for (local dy = -radius; dy <= radius; dy++) {
					if (abs(dx) + abs(dy) != radius) continue;
					local tile = this.Offset(centre, dx, dy);
					if (this.IsRoad(tile) && AICompany.CanBuildFactionRoadAt(tile)) return tile;
				}
			}
		}
		return AIMap.TILE_INVALID;
	}

	function Connected(a, b) {
		return AIRoad.AreRoadTilesConnected(a, b) && AIRoad.AreRoadTilesConnected(b, a);
	}

	function Candidate(tile) {
		if (!AIMap.IsValidTile(tile)) return false;
		if (this.IsRoad(tile)) return true;
		return AITile.IsBuildable(tile) && !AIRoad.IsRoadTile(tile) && !AITile.IsWaterTile(tile) &&
			AITile.GetSlope(tile) == AITile.SLOPE_FLAT && AICompany.CanBuildFactionRoadAt(tile);
	}

	function EdgeKey(a, b) {
		return a < b ? a + ":" + b : b + ":" + a;
	}

	function EdgeCost(a, b, banned) {
		if (this.EdgeKey(a, b) in banned) return -1;
		if (this.IsRoad(a) && this.IsRoad(b) && this.Connected(a, b)) return 1;
		/* New road bits on either tile need political permission. Ordinary command
		 * checks are applied at construction time, including cost and ownership. */
		if (!AICompany.CanBuildFactionRoadAt(a) || !AICompany.CanBuildFactionRoadAt(b)) return -1;
		return 4;
	}

	function FindPath(start, goal, banned) {
		if (start == goal) return [start];
		if (AIMap.DistanceManhattan(start, goal) > 96) return null;
		local open = AIList();
		open.Sort(AIList.SORT_BY_VALUE, AIList.SORT_ASCENDING);
		local g = {};
		local predecessor = {};
		g[start] <- 0;
		open.AddItem(start, AIMap.DistanceManhattan(start, goal));
		local expanded = 0;
		while (!open.IsEmpty() && expanded < 8000) {
			local here = open.Begin();
			open.RemoveItem(here);
			expanded++;
			if (here == goal) {
				local path = [goal];
				while (here != start) {
					here = predecessor[here];
					path.append(here);
					if (path.len() > 129) return null;
				}
				path.reverse();
				return path;
			}
			foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
				local next = this.Offset(here, d[0], d[1]);
				if (!this.Candidate(next)) continue;
				/* Bound detours and prefer short links; no arbitrary map-wide search. */
				if (AIMap.DistanceManhattan(start, next) + AIMap.DistanceManhattan(next, goal) > 128) continue;
				local cost = this.EdgeCost(here, next, banned);
				if (cost < 0) continue;
				local score = g[here] + cost;
				if (next in g && g[next] <= score) continue;
				g[next] <- score;
				predecessor[next] <- here;
				local priority = score + AIMap.DistanceManhattan(next, goal);
				if (open.HasItem(next)) open.SetValue(next, priority);
				else open.AddItem(next, priority);
			}
			if (expanded % 200 == 0) this.Sleep(1);
		}
		return null;
	}

	function LinkEligible(link) {
		return this.CurrentIdentity() && AITown.IsValidTown(link.id) && AITown.IsValidTown(link.source) &&
			AITown.GetFactionID(link.id) == this.faction && AITown.GetFactionID(link.source) == this.faction;
	}

	function BuildPath(path, banned, link) {
		for (local i = 1; i < path.len(); i++) {
			if (!this.LinkEligible(link)) return false;
			local a = path[i - 1];
			local b = path[i];
			if (this.IsRoad(a) && this.IsRoad(b) && this.Connected(a, b)) continue;
			/* Preserve working capital and budget; recheck policy after planner yields. */
			if (AICompany.GetFactionID(AICompany.COMPANY_SELF) != this.faction ||
					AICompany.GetFactionCapital(AICompany.COMPANY_SELF) != this.capital ||
					AICompany.GetBankBalance(AICompany.COMPANY_SELF) < 20000) return false;
			if (!this.Candidate(a) || !this.Candidate(b) ||
					!AICompany.CanBuildFactionRoadAt(a) || !AICompany.CanBuildFactionRoadAt(b)) {
				banned[this.EdgeKey(a,b)] <- true;
				return false;
			}
			AIRoad.BuildRoad(a, b);
			if (!this.IsRoad(a) || !this.IsRoad(b) || !this.Connected(a, b)) {
				banned[this.EdgeKey(a,b)] <- true;
				return false;
			}
		}
		return true;
	}

	function ChooseLink(towns) {
		local best = null;
		foreach (id, goal in towns) {
			if (id in this.anchors) continue;
			foreach (source, start in this.anchors) {
				local key = source + ":" + id;
				if (key in this.blocked) continue;
				local distance = AIMap.DistanceManhattan(start, goal);
				if (distance > 96) continue;
				if (best == null || distance < best.distance ||
						(distance == best.distance && (id < best.id || (id == best.id && source < best.source)))) {
					best = { id = id, source = source, start = start, goal = goal, distance = distance, key = key };
				}
			}
		}
		return best;
	}

	/* One pilot passenger service. All vehicle orders and construction use the
	 * standard NoAI API. No cargo is created by this script. */
	function CurrentIdentity() {
		return AICompany.GetFactionID(AICompany.COMPANY_SELF) == this.faction &&
			AICompany.GetFactionCapital(AICompany.COMPANY_SELF) == this.capital;
	}

	/* Political eligibility is independent of cached road connectivity. */
	function ServiceEligible(s) {
		return s != null && this.CurrentIdentity() && s.faction == this.faction && s.capital == this.capital &&
			AITown.IsValidTown(s.town) && AITown.GetFactionID(s.town) == this.faction;
	}

	function IsRetainedBus(vehicle) {
		foreach (s in this.retained_services) if (s.bus == vehicle) return true;
		return false;
	}

	function ReconcileService() {
		if (this.service != null && !this.ServiceEligible(this.service)) {
			this.retained_services.append(this.service);
			this.service = null;
			AILog.Info("Pilot bus: political assignment changed; existing assets retained.");
		}
		if (this.service != null) return;
		/* Reuse an old record if its destination returns to the faction. */
		for (local i = 0; i < this.retained_services.len(); i++) {
			local s = this.retained_services[i];
			if (!this.ServiceEligible(s) || !(s.town in this.anchors)) continue;
			this.service = s;
			this.retained_services.remove(i);
			AILog.Info("Pilot bus: restored prior service record.");
			break;
		}
	}

	function FindBusEngine() {
		local best = null;
		local best_price = null;
		foreach (engine, value in AIEngineList(AIVehicle.VT_ROAD)) {
			if (!AIEngine.IsBuildable(engine) || AIEngine.IsArticulated(engine) ||
					!AIEngine.CanRunOnRoad(engine, AIRoad.ROADTYPE_ROAD) ||
					!AIEngine.HasPowerOnRoad(engine, AIRoad.ROADTYPE_ROAD)) continue;
			local cargo = AIEngine.GetCargoType(engine);
			if (!AICargo.IsValidCargo(cargo) || !AICargo.HasCargoClass(cargo, AICargo.CC_PASSENGERS) ||
					AIEngine.GetCapacity(engine) <= 0) continue;
			local price = AIEngine.GetPrice(engine);
			if (best == null || price < best_price || (price == best_price && engine < best)) {
				best = engine;
				best_price = price;
			}
		}
		return best;
	}

	/* Walk bidirectional existing road edges only. Restrict local searches to
	 * the town vicinity; a separate larger search verifies the final route. */
	function RoadComponent(start, centre, radius, limit) {
		local queue = [];
		local seen = {};
		if (!this.IsRoad(start)) return seen;
		queue.append(start);
		seen[start] <- true;
		for (local i = 0; i < queue.len() && i < limit; i++) {
			local here = queue[i];
			foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
				local next = this.Offset(here, d[0], d[1]);
				if (!this.IsRoad(next) || next in seen || !this.Connected(here, next)) continue;
				if (centre != null && AIMap.DistanceManhattan(centre, next) > radius) continue;
				if (queue.len() >= limit) continue;
				seen[next] <- true;
				queue.append(next);
			}
			if (i % 200 == 199) this.Sleep(1);
		}
		return seen;
	}

	function FacilityExists(tile, depot) {
		if (!AIMap.IsValidTile(tile) || AITile.GetOwner(tile) != AICompany.ResolveCompanyID(AICompany.COMPANY_SELF)) return false;
		if (depot) return AIRoad.IsRoadDepotTile(tile);
		if (!AIRoad.IsRoadStationTile(tile)) return false;
		local station = AIStation.GetStationID(tile);
		return AIStation.IsValidStation(station) && AIStation.HasStationType(station, AIStation.STATION_BUS_STOP);
	}

	function FacilityFront(tile, depot) {
		return depot ? AIRoad.GetRoadDepotFrontTile(tile) : AIRoad.GetRoadStationFrontTile(tile);
	}

	function EnsureFacility(slot, anchor, centre, cargo, depot) {
		local roads = this.RoadComponent(anchor, centre, 12, 512);
		if (!this.ServiceEligible(this.service)) return false;
		local tile = this.service[slot];
		if (this.FacilityExists(tile, depot)) {
			local front = this.FacilityFront(tile, depot);
			if (!(front in roads)) return false;
			if (this.Connected(front, tile)) return true;
			if (!this.ServiceEligible(this.service) || AICompany.GetBankBalance(AICompany.COMPANY_SELF) < 20000 ||
					!AICompany.CanBuildFactionRoadAt(front) || !AICompany.CanBuildFactionRoadAt(tile)) return false;
			AIRoad.BuildRoad(front, tile);
			return this.Connected(front, tile);
		}
		this.service[slot] = AIMap.TILE_INVALID;
		local candidates = [];
		foreach (front, unused in roads) {
			foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
				local site = this.Offset(front, d[0], d[1]);
				if (!AIMap.IsValidTile(site) || AIMap.DistanceManhattan(centre, site) > 8 ||
						this.IsRoad(site) || !this.Candidate(site) || !AICompany.CanBuildFactionRoadAt(front)) continue;
				local score = depot ? 0 : AITile.GetCargoProduction(site, cargo, 1, 1, 3);
				if (!depot && (score <= 0 || AITile.GetCargoAcceptance(site, cargo, 1, 1, 3) < 8)) continue;
				candidates.append({tile = site, front = front, score = score, distance = AIMap.DistanceManhattan(centre, site)});
			}
		}
		candidates.sort(function(a,b) {
			if (a.score != b.score) return b.score - a.score;
			if (a.distance != b.distance) return a.distance - b.distance;
			if (a.tile != b.tile) return a.tile < b.tile ? -1 : 1;
			return a.front == b.front ? 0 : (a.front < b.front ? -1 : 1);
		});
		local tries = 0;
		foreach (site in candidates) {
			if (++tries > 24) break;
			if (!this.ServiceEligible(this.service) || AICompany.GetBankBalance(AICompany.COMPANY_SELF) < 20000) return false;
			if (!this.Candidate(site.tile) || this.IsRoad(site.tile) || !this.IsRoad(site.front) ||
					!AICompany.CanBuildFactionRoadAt(site.front)) continue;
			/* Save the intended tile before the yielding construction command. */
			this.service[slot] = site.tile;
			local built = depot ? AIRoad.BuildRoadDepot(site.tile, site.front) :
				AIRoad.BuildRoadStation(site.tile, site.front, AIRoad.ROADVEHTYPE_BUS, AIStation.STATION_NEW);
			if (!built) {
				this.service[slot] = AIMap.TILE_INVALID;
				continue;
			}
			if (!this.Connected(site.front, site.tile) && this.ServiceEligible(this.service) &&
					AICompany.GetBankBalance(AICompany.COMPANY_SELF) >= 20000 &&
					AICompany.CanBuildFactionRoadAt(site.front) && AICompany.CanBuildFactionRoadAt(site.tile)) {
				AIRoad.BuildRoad(site.front, site.tile);
			}
			return this.Connected(site.front, site.tile);
		}
		return false;
	}

	function ChooseServiceTown(root) {
		local best = null;
		local distance = null;
		foreach (id, anchor in this.anchors) {
			if (id == root || AITown.GetFactionID(id) != this.faction) continue;
			local d = AIMap.DistanceManhattan(this.anchors[root], anchor);
			if (best == null || d < distance || (d == distance && id < best)) {
				best = id;
				distance = d;
			}
		}
		return best;
	}

	function PilotService(root) {
		this.ReconcileService();
		if (this.service != null && this.service.complete) return;
		if (this.service == null) {
			local town = this.ChooseServiceTown(root);
			if (town == null) return;
			this.service = { faction = this.faction, capital = this.capital, town = town,
				capital_stop = AIMap.TILE_INVALID, town_stop = AIMap.TILE_INVALID,
				depot = AIMap.TILE_INVALID, bus = -1, complete = false };
		}
		local s = this.service;
		/* Do not acquire new assets for an old political assignment. Keep
		 * existing vehicles and facilities intact for manual administration. */
		if (!this.ServiceEligible(s) || !(s.town in this.anchors)) return;
		local engine = this.FindBusEngine();
		if (engine == null) { AILog.Info("Pilot bus: no suitable passenger engine available."); return; }
		local cargo = AIEngine.GetCargoType(engine);
		if (!AIVehicle.IsValidVehicle(s.bus) && AICompany.GetBankBalance(AICompany.COMPANY_SELF) < AIEngine.GetPrice(engine) + 20000) return;
		if (!this.EnsureFacility("capital_stop", this.anchors[root], this.capital, cargo, false)) {
			AILog.Info("Pilot bus: capital stop blocked or deferred.");
			return;
		}
		if (!this.EnsureFacility("town_stop", this.anchors[s.town], AITown.GetLocation(s.town), cargo, false)) {
			AILog.Info("Pilot bus: destination stop blocked or deferred.");
			return;
		}
		if (!this.EnsureFacility("depot", this.anchors[root], this.capital, cargo, true)) {
			AILog.Info("Pilot bus: depot blocked or deferred.");
			return;
		}
		if (AIStation.GetStationID(s.capital_stop) == AIStation.GetStationID(s.town_stop)) return;
		local roads = this.RoadComponent(this.FacilityFront(s.depot, true), null, 0, 8000);
		if (!(this.FacilityFront(s.capital_stop, false) in roads) || !(this.FacilityFront(s.town_stop, false) in roads)) {
			AILog.Warning("Pilot bus: stops and depot are not connected.");
			return;
		}
		if (!this.ServiceEligible(s)) return;
		if (!AIVehicle.IsValidVehicle(s.bus)) {
			/* Recover a parked, unordered passenger bus if a save occurred
			 * during the purchase command. The AI uses this dedicated depot. */
			foreach (vehicle, unused in AIVehicleList()) {
				if (this.IsRetainedBus(vehicle) || !AIVehicle.IsValidVehicle(vehicle) || AIVehicle.GetVehicleType(vehicle) != AIVehicle.VT_ROAD ||
						!AIVehicle.IsStoppedInDepot(vehicle) || AIVehicle.GetLocation(vehicle) != s.depot || AIOrder.GetOrderCount(vehicle) != 0) continue;
				local existing_engine = AIVehicle.GetEngineType(vehicle);
				if (AIEngine.IsValidEngine(existing_engine) && AICargo.IsValidCargo(AIEngine.GetCargoType(existing_engine)) &&
						AICargo.HasCargoClass(AIEngine.GetCargoType(existing_engine), AICargo.CC_PASSENGERS)) {
					s.bus = vehicle;
					break;
				}
			}
			if (!AIVehicle.IsValidVehicle(s.bus)) {
				if (!this.ServiceEligible(s) || AICompany.GetBankBalance(AICompany.COMPANY_SELF) < AIEngine.GetPrice(engine) + 20000) return;
				s.bus = AIVehicle.BuildVehicle(s.depot, engine);
			}
			if (!AIVehicle.IsValidVehicle(s.bus)) return;
		}
		if (!this.ServiceEligible(s)) return;
		local count = AIOrder.GetOrderCount(s.bus);
		if (count < 0 || count > 2) return;
		if (count >= 1 && AIStation.GetStationID(AIOrder.GetOrderDestination(s.bus, 0)) != AIStation.GetStationID(s.capital_stop)) return;
		if (count == 2 && AIStation.GetStationID(AIOrder.GetOrderDestination(s.bus, 1)) != AIStation.GetStationID(s.town_stop)) return;
		if (count == 0 && !AIOrder.AppendOrder(s.bus, s.capital_stop, AIOrder.OF_NONE)) return;
		if (!this.ServiceEligible(s)) return;
		if (AIOrder.GetOrderCount(s.bus) == 1 && !AIOrder.AppendOrder(s.bus, s.town_stop, AIOrder.OF_NONE)) return;
		if (!this.ServiceEligible(s) || AIOrder.GetOrderCount(s.bus) != 2) return;
		if (AIVehicle.GetState(s.bus) == AIVehicle.VS_STOPPED || AIVehicle.GetState(s.bus) == AIVehicle.VS_IN_DEPOT) {
			if (!AIVehicle.StartStopVehicle(s.bus)) return;
		}
		s.complete = true;
		AILog.Info("Pilot bus service launched: capital to " + AITown.GetName(s.town));
	}


	/* One strategic cargo pilot, initially seeking an existing bidirectional
	 * road corridor. Use ordinary paid construction and cargo delivery. */
	/* Choose one truck per mapped cargo, preferring a default engine to
	 * a refit, then price. Include refittable non-articulated trucks. */
	function FreightEngines() {
		local engines = [];
		foreach (engine, unused in AIEngineList(AIVehicle.VT_ROAD)) {
			if (!AIEngine.IsBuildable(engine) || AIEngine.IsArticulated(engine) ||
					!AIEngine.CanRunOnRoad(engine, AIRoad.ROADTYPE_ROAD) ||
					!AIEngine.HasPowerOnRoad(engine, AIRoad.ROADTYPE_ROAD) || AIEngine.GetCapacity(engine) <= 0) continue;
			local default_cargo = AIEngine.GetCargoType(engine);
			if (!AICargo.IsValidCargo(default_cargo) || AICargo.HasCargoClass(default_cargo, AICargo.CC_PASSENGERS)) continue;
			engines.append({id = engine, cargo = default_cargo, price = AIEngine.GetPrice(engine)});
		}
		local ranked = [];
		foreach (cargo, unused in AICargoList()) {
			local need = AICompany.GetFactionCargoShortfall(cargo);
			if (need < 0) continue;
			local label = AICargo.GetCargoLabel(cargo);
			local best = null;
			foreach (candidate in engines) {
				local refit = candidate.cargo != cargo;
				if (refit && !AIEngine.CanRefitCargo(candidate.id, cargo)) continue;
				if (best == null || (best.refit && !refit) ||
						(best.refit == refit && (candidate.price < best.price ||
						(candidate.price == best.price && candidate.id < best.engine)))) {
					best = {engine = candidate.id, cargo = cargo, need = need, price = candidate.price,
						refit = refit, coal = label == "COAL" ? 1 : 0};
				}
			}
			if (best != null) ranked.append(best);
			if (this.freight == null && !this.FreightCargoServed(cargo)) {
				AILog.Info("Strategic cargo " + label + ": shortfall " + need +
					(best == null ? "; no suitable road truck." : (best.refit ? "; refittable truck available." : "; default truck available.")));
			}
		}
		ranked.sort(function(a,b) {
			if (a.need != b.need) return a.need > b.need ? -1 : 1;
			if (a.coal != b.coal) return b.coal - a.coal;
			if (a.price != b.price) return a.price < b.price ? -1 : 1;
			return a.engine == b.engine ? (a.cargo == b.cargo ? 0 : (a.cargo < b.cargo ? -1 : 1)) : (a.engine < b.engine ? -1 : 1);
		});
		return ranked;
	}

	/* One route per cargo label for this faction/capital. Keep existing
	 * assets and do not reuse completed route vehicles for new services. */
	function FreightCargoServed(cargo) {
		local label = AICargo.GetCargoLabel(cargo);
		foreach (route in this.freight_routes) {
			if (route.faction != this.faction || route.capital != this.capital) continue;
			if ("cargo_label" in route) {
				if (route.cargo_label == label) return true;
			} else if (route.cargo == cargo) return true;
		}
		return false;
	}

	function FreightVehicleRecorded(vehicle) {
		foreach (route in this.freight_routes) if (route.vehicle == vehicle) return true;
		return false;
	}

	function FreightEligible(f) {
		return f != null && this.CurrentIdentity() && f.faction == this.faction &&
			f.capital == this.capital && AIIndustry.IsValidIndustry(f.industry) &&
			AIIndustry.GetLocation(f.industry) == f.industry_tile &&
			AICargo.IsValidCargo(f.cargo) && AICompany.GetFactionCargoShortfall(f.cargo) >= 0 &&
			(!("cargo_label" in f) || AICargo.GetCargoLabel(f.cargo) == f.cargo_label);
	}

	/* Choose a clear bay or depot next to the already connected road set.
	 * kind 0 = productive source, 1 = receiver without ordinary acceptance,
	 * 2 = depot. Select stable nearest-site/front tie breaks. */
	function FreightSite(centre, roads, cargo, kind, excluded, spur_start = null) {
		local radius = AIStation.GetCoverageRadius(AIStation.STATION_TRUCK_STOP);
		local best = null;
		local range = kind == 0 ? 12 : 16;
		for (local dx = -range; dx <= range; dx++) {
			for (local dy = -range; dy <= range; dy++) {
				if (abs(dx) + abs(dy) > range) continue;
				local site = this.Offset(centre, dx, dy);
				if (!AIMap.IsValidTile(site) || this.IsRoad(site) || !this.Candidate(site)) continue;
				local reserved = false;
				foreach (tile in excluded) if (tile == site) { reserved = true; break; }
				if (reserved) continue;
				if (kind == 0 && AITile.GetCargoProduction(site, cargo, 1, 1, radius) <= 0) continue;
				if (kind == 1 && AITile.GetCargoAcceptance(site, cargo, 1, 1, radius) >= 8) continue;
				foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
					local front = this.Offset(site, d[0], d[1]);
					if (!AIMap.IsValidTile(front) || !AICompany.CanBuildFactionRoadAt(front)) continue;
					local front_reserved = false;
					foreach (tile in excluded) if (tile == front) { front_reserved = true; break; }
					if (front_reserved) continue;
					if (spur_start == null) {
						if (!(front in roads) || !this.IsRoad(front)) continue;
					} else {
						if (!this.Candidate(front) || AIMap.DistanceManhattan(spur_start, front) > 32) continue;
					}
					local distance = spur_start == null ? AIMap.DistanceManhattan(centre, site) :
						AIMap.DistanceManhattan(spur_start, front);
					if (best == null || distance < best.distance ||
							(distance == best.distance && (site < best.tile || (site == best.tile && front < best.front)))) {
						best = { tile = site, front = front, distance = distance };
					}
				}
			}
		}
		return best;
	}

	function ChooseFreight(root, cargo) {
		local roads = this.RoadComponent(this.anchors[root], null, 0, 8000);
		if (!this.CurrentIdentity()) return null;
		local dest = this.FreightSite(this.capital, roads, cargo, 1, []);
		if (dest == null) { AILog.Info("Freight pilot: no clear capital-area warehouse site within 16 tiles."); return null; }
		local depot = this.FreightSite(this.capital, roads, cargo, 2, [dest.tile]);
		if (depot == null) { AILog.Info("Freight pilot: no clear capital-area depot site."); return null; }
		local industries = [];
		foreach (industry, unused in AIIndustryList_CargoProducing(cargo)) {
			local centre = AIIndustry.GetLocation(industry);
			if (!AIMap.IsValidTile(centre)) continue;
			local distance = AIMap.DistanceManhattan(centre, this.capital);
			if (distance > 96 || AIIndustry.GetLastMonthProduction(industry, cargo) <= 0) continue;
			industries.append({id = industry, centre = centre, distance = distance});
		}
		industries.sort(function(a,b) {
			if (a.distance != b.distance) return a.distance - b.distance;
			return a.id == b.id ? 0 : (a.id < b.id ? -1 : 1);
		});
		if (industries.len() == 0) { AILog.Info("Freight pilot: no producing " + AICargo.GetCargoLabel(cargo) + " industry within 96 tiles with positive last-month production."); return null; }
		AILog.Info("Freight pilot: " + industries.len() + " nearby producing " + AICargo.GetCargoLabel(cargo) + " industries.");
		local attempts = 0;
		local spur_attempts = 0;
		foreach (candidate in industries) {
			if (++attempts > 24 || !this.CurrentIdentity()) break;
			if (!AIIndustry.IsValidIndustry(candidate.id) || AIIndustry.GetLocation(candidate.id) != candidate.centre) continue;
			if (++spur_attempts > 4) break;
			local source = this.FindFreightApproach(candidate.centre, roads, cargo, dest, depot);
			if (source == null) {
				AILog.Info("Freight pilot: no usable pickup approach for " + AIIndustry.GetName(candidate.id) + ".");
				continue;
			}
			return { faction = this.faction, capital = this.capital, industry = candidate.id,
				industry_tile = candidate.centre, cargo = cargo, cargo_label = AICargo.GetCargoLabel(cargo),
				source = {tile = source.tile, front = source.front, distance = source.distance}, receiver = dest, depot = depot,
				source_built = false, receiver_built = false, depot_built = false,
				vehicle = -1, purchase_pending = false, complete = false };
		}
		return null;
	}

	/* Search all eligible pickup bays against the capital's connected roads.
	 * Multi-source breadth-first search avoids the old nearest-bay dead end.
	 * No construction occurs until a route is selected. Bound radius, length
	 * and work; only ordinary roads and flat clear terrain are candidates. */
	function FindFreightApproach(centre, roads, cargo, dest, depot, fixed = null) {
		local targets = {};
		local radius = AIStation.GetCoverageRadius(AIStation.STATION_TRUCK_STOP);
		local reserved = {};
		reserved[dest.tile] <- true;
		reserved[depot.tile] <- true;
		local bay_count = 0;
		if (fixed != null) {
			if (!AIMap.IsValidTile(fixed.front) || !this.Candidate(fixed.front)) return null;
			reserved[fixed.tile] <- true;
			targets[fixed.front] <- [fixed.tile];
			bay_count = 1;
		} else {
			for (local dx = -16; dx <= 16; dx++) {
				for (local dy = -16; dy <= 16; dy++) {
					if (abs(dx) + abs(dy) > 16) continue;
					local site = this.Offset(centre, dx, dy);
					if (!AIMap.IsValidTile(site) || site in reserved || this.IsRoad(site) ||
							!this.Candidate(site) || AIMap.DistanceManhattan(site, dest.tile) < 8 ||
							AITile.GetCargoProduction(site, cargo, 1, 1, radius) <= 0) continue;
					local has_front = false;
					foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
						local front = this.Offset(site, d[0], d[1]);
						if (!AIMap.IsValidTile(front) || front in reserved || !this.Candidate(front) ||
								!AICompany.CanBuildFactionRoadAt(front)) continue;
						if (!(front in targets)) targets[front] <- [];
						targets[front].append(site);
						has_front = true;
					}
					if (has_front) bay_count++;
				}
			}
		}
		if (bay_count == 0) { AILog.Info("Freight approach: no permitted flat pickup bay with cargo catchment."); return null; }
		local seeds = [];
		foreach (tile, unused in roads) {
			if (AIMap.DistanceManhattan(tile, centre) <= 76 && !(tile in reserved) && this.IsRoad(tile)) seeds.append(tile);
		}
		seeds.sort(function(a,b) { return a == b ? 0 : (a < b ? -1 : 1); });
		if (seeds.len() == 0) { AILog.Info("Freight approach: no connected road within 76 tiles of industry."); return null; }
		local queue = [];
		local distance = {};
		local parent = {};
		foreach (tile in seeds) { queue.append(tile); distance[tile] <- 0; }
		AILog.Info("Freight approach: " + bay_count + " pickup bays; " + seeds.len() + " connected road starts.");
		local limit = 12000;
		for (local i = 0; i < queue.len() && i < limit; i++) {
			if (i % 200 == 0 && !this.CurrentIdentity()) return null;
			local here = queue[i];
			if (here in targets) {
				local path = [here];
				local p = here;
				local used = {};
				used[p] <- true;
				while (p in parent) {
					p = parent[p];
					path.append(p);
					used[p] <- true;
				}
				foreach (site in targets[here]) {
					if (site in used) continue;
					path.reverse();
					AILog.Info("Freight approach: found pickup with " + (path.len() - 1) + " road edges.");
					return {tile = site, front = here, distance = distance[here], spur_path = path};
				}
			}
			if (distance[here] >= 80) continue;
			foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
				local next = this.Offset(here, d[0], d[1]);
				if (!AIMap.IsValidTile(next) || next in distance || next in reserved ||
						AIMap.DistanceManhattan(next, centre) > 76 || !this.Candidate(next)) continue;
				if (!(this.IsRoad(here) && this.IsRoad(next) && this.Connected(here,next)) &&
						(!AICompany.CanBuildFactionRoadAt(here) || !AICompany.CanBuildFactionRoadAt(next))) continue;
				if (queue.len() >= limit) continue;
				distance[next] <- distance[here] + 1;
				parent[next] <- here;
				queue.append(next);
			}
			if (i % 200 == 199) this.Sleep(1);
		}
		AILog.Info("Freight approach: " + queue.len() + " tiles searched; no valid pickup corridor within limits.");
		return null;
	}

	/* Restrict new industrial road spurs to a nearby existing component. */
	function NearestFreightRoad(target, roads, limit) {
		local best = null;
		local distance = limit + 1;
		foreach (tile, unused in roads) {
			local d = AIMap.DistanceManhattan(tile, target);
			if (d > limit || !AICompany.CanBuildFactionRoadAt(tile)) continue;
			if (d < distance || (d == distance && (best == null || tile < best))) {
				best = tile;
				distance = d;
			}
		}
		return best;
	}

	function FreightReservedEdges(tiles) {
		local banned = {};
		foreach (tile in tiles) {
			foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
				local next = this.Offset(tile, d[0], d[1]);
				if (AIMap.IsValidTile(next)) banned[this.EdgeKey(tile, next)] <- true;
			}
		}
		return banned;
	}

	function EnsureFreightRoad(f, root) {
		local roads = this.RoadComponent(this.anchors[root], null, 0, 8000);
		if (!this.FreightEligible(f)) return false;
		if (f.source.front in roads) return true;
		local banned = this.FreightReservedEdges([f.source.tile, f.receiver.tile, f.depot.tile]);
		local approach = this.FindFreightApproach(f.industry_tile, roads, f.cargo, f.receiver, f.depot, f.source);
		if (approach == null) return false;
		local start = approach.spur_path[0];
		for (local attempt = 0; attempt < 2; attempt++) {
			if (!this.FreightEligible(f)) return false;
			local path = attempt == 0 ? approach.spur_path : this.FindPath(start, f.source.front, banned);
			if (path == null || path.len() > 81) { AILog.Info("Freight pilot: no feasible industry road spur."); return false; }
			local success = true;
			for (local i = 1; i < path.len(); i++) {
				if (!this.FreightEligible(f) || AICompany.GetBankBalance(AICompany.COMPANY_SELF) < 20000) return false;
				local a = path[i - 1];
				local b = path[i];
				if (this.IsRoad(a) && this.IsRoad(b) && this.Connected(a, b)) continue;
				if (!this.Candidate(a) || !this.Candidate(b) || !AICompany.CanBuildFactionRoadAt(a) ||
						!AICompany.CanBuildFactionRoadAt(b)) {
					banned[this.EdgeKey(a,b)] <- true;
					success = false;
					break;
				}
				AIRoad.BuildRoad(a, b);
				if (!this.IsRoad(a) || !this.IsRoad(b) || !this.Connected(a,b)) {
					banned[this.EdgeKey(a,b)] <- true;
					success = false;
					break;
				}
			}
			if (success && this.FreightEligible(f)) {
				AILog.Info("Freight pilot: industrial road spur connected.");
				return true;
			}
		}
		AILog.Info("Freight pilot: industrial road construction blocked or deferred.");
		return false;
	}

	function FreightFacilityValid(site, depot) {
		if (!AIMap.IsValidTile(site.tile) ||
				AITile.GetOwner(site.tile) != AICompany.ResolveCompanyID(AICompany.COMPANY_SELF)) return false;
		if (depot) return AIRoad.IsRoadDepotTile(site.tile) && AIRoad.GetRoadDepotFrontTile(site.tile) == site.front;
		if (!AIRoad.IsRoadStationTile(site.tile) || AIRoad.GetRoadStationFrontTile(site.tile) != site.front) return false;
		local station = AIStation.GetStationID(site.tile);
		return AIStation.IsValidStation(station) && AIStation.HasStationType(station, AIStation.STATION_TRUCK_STOP);
	}

	function FreightCanBuild(f, site) {
		return this.FreightEligible(f) && AICompany.GetBankBalance(AICompany.COMPANY_SELF) >= 20000 &&
			this.IsRoad(site.front) && AICompany.CanBuildFactionRoadAt(site.front) &&
			AICompany.CanBuildFactionRoadAt(site.tile);
	}

	function EnsureFreightFacility(f, slot, depot) {
		local site = f[slot];
		local built_key = slot + "_built";
		if (!this.FreightEligible(f)) return false;
		if (!this.FreightFacilityValid(site, depot)) {
			/* Do not replace a previously completed or demolished facility. */
			if (f[built_key] || !this.FreightCanBuild(f, site) || !this.Candidate(site.tile) || this.IsRoad(site.tile)) return false;
			local built = depot ? AIRoad.BuildRoadDepot(site.tile, site.front) :
				AIRoad.BuildRoadStation(site.tile, site.front, AIRoad.ROADVEHTYPE_TRUCK, AIStation.STATION_NEW);
			if (!built) { AILog.Info("Freight pilot: " + slot + " build failed: " + AIError.GetLastErrorString()); return false; }
			if (!this.FreightFacilityValid(site, depot)) { AILog.Warning("Freight pilot: " + slot + " built but ownership or orientation check failed."); return false; }
		}
		f[built_key] = true;
		if (!this.Connected(site.front, site.tile)) {
			if (!this.FreightCanBuild(f, site)) return false;
			AIRoad.BuildRoad(site.front, site.tile);
		}
		return this.Connected(site.front, site.tile);
	}

	function FreightVehicleMatches(f, vehicle) {
		return AIVehicle.IsValidVehicle(vehicle) && AIVehicle.GetVehicleType(vehicle) == AIVehicle.VT_ROAD &&
			AIVehicle.GetCapacity(vehicle, f.cargo) > 0;
	}

	function PilotFreight(root) {
		if (this.freight != null && this.freight.complete) {
			this.freight_routes.append(this.freight);
			this.freight = null;
			AILog.Info("Strategic logistics: " + this.freight_routes.len() + " completed route records retained.");
		}
		/* Bound the first multi-route prototype to three total route records. */
		if (this.freight == null && this.freight_routes.len() >= 3) return;
		if (this.GetTick() < this.freight_next_tick) return;
		this.freight_next_tick = this.GetTick() + 1000;
		if (!this.CurrentIdentity()) return;
		local ranked = this.FreightEngines();
		local engine = null;
		if (this.freight == null) {
			if (ranked.len() == 0) { AILog.Info("Freight pilot: no buildable strategic road truck."); return; }
			local attempts = 0;
			foreach (choice in ranked) {
				if (!this.CurrentIdentity()) return;
				if (this.FreightCargoServed(choice.cargo)) continue;
				/* After the first route, expand only for an actual shortfall. */
				if (this.freight_routes.len() > 0 && choice.need <= 0) continue;
				if (AICompany.GetBankBalance(AICompany.COMPANY_SELF) < choice.price + 20000) continue;
				if (++attempts > 7) break;
				AILog.Info("Freight pilot: evaluating " + AICargo.GetCargoLabel(choice.cargo) +
					" (monthly shortfall " + choice.need + ").");
				local plan = this.ChooseFreight(root, choice.cargo);
				if (plan == null) continue;
				this.freight = plan;
				engine = choice.engine;
				AILog.Info("Freight pilot: selected " + AICargo.GetCargoLabel(choice.cargo) +
					" source and capital warehouse site.");
				break;
			}
			if (this.freight == null) { AILog.Info("Freight pilot: no affordable feasible unserved cargo with qualifying demand."); return; }
		} else {
			foreach (choice in ranked) {
				if (choice.cargo == this.freight.cargo) { engine = choice.engine; break; }
			}
		}
		local f = this.freight;
		/* Retain existing assets if the company/capital changes or the source
		 * disappears. Do not create another pilot or reassign its warehouse. */
		if (!this.FreightEligible(f)) { AILog.Info("Freight pilot: source or faction identity changed; assets retained."); return; }
		if (engine != null && AIEngine.GetCargoType(engine) != f.cargo && !AIEngine.CanRefitCargo(engine, f.cargo)) engine = null;
		if (!AIVehicle.IsValidVehicle(f.vehicle) && !f.purchase_pending &&
				(engine == null || AICompany.GetBankBalance(AICompany.COMPANY_SELF) < AIEngine.GetPrice(engine) + 20000)) return;
		local radius = AIStation.GetCoverageRadius(AIStation.STATION_TRUCK_STOP);
		if (AITile.GetCargoProduction(f.source.tile, f.cargo, 1, 1, radius) <= 0) { AILog.Info("Freight pilot: pickup no longer has selected cargo production."); return; }
		if (AITile.GetCargoAcceptance(f.receiver.tile, f.cargo, 1, 1, radius) >= 8) { AILog.Info("Freight pilot: receiver overlaps normal cargo acceptance."); return; }
		if (!this.EnsureFreightRoad(f, root)) return;
		if (!this.EnsureFreightFacility(f, "source", false) ||
				!this.EnsureFreightFacility(f, "receiver", false) ||
				!this.EnsureFreightFacility(f, "depot", true)) { AILog.Info("Freight pilot: facilities blocked or deferred."); return; }
		local source = AIStation.GetStationID(f.source.tile);
		local receiver = AIStation.GetStationID(f.receiver.tile);
		if (source == receiver || !AIStation.IsValidStation(source) || !AIStation.IsValidStation(receiver)) return;
		if (AIStation.GetWarehouseFactionID(source) != 0) return;
		local roads = this.RoadComponent(f.depot.front, null, 0, 8000);
		if (!(f.source.front in roads) || !(f.receiver.front in roads) ||
				!this.FreightEligible(f) || !this.FreightFacilityValid(f.source, false) ||
				!this.FreightFacilityValid(f.receiver, false) || !this.FreightFacilityValid(f.depot, true) ||
				!this.Connected(f.source.front, f.source.tile) || !this.Connected(f.receiver.front, f.receiver.tile) ||
				!this.Connected(f.depot.front, f.depot.tile)) return;
		if (AIStation.GetStationID(f.source.tile) != source || AIStation.GetStationID(f.receiver.tile) != receiver) return;
		local recipient = AIStation.GetWarehouseFactionID(receiver);
		if (recipient != 0 && recipient != f.faction) return;
		if (recipient == 0 && !AIStation.DesignateFactionWarehouse(receiver)) { AILog.Warning("Freight pilot: native warehouse designation failed: " + AIError.GetLastErrorString()); return; }
		if (!this.FreightEligible(f) || AIStation.GetWarehouseFactionID(receiver) != f.faction ||
				!AIStation.WarehouseAcceptsCargo(receiver, f.cargo)) { AILog.Warning("Freight pilot: receiver does not accept selected strategic cargo."); return; }
		if (!AIVehicle.IsValidVehicle(f.vehicle)) {
			if (f.vehicle != -1 && !f.purchase_pending) return;
			if (f.purchase_pending) {
				/* Save during a yielding purchase: recover exactly one matching
				 * unordered vehicle in the dedicated depot, otherwise defer. */
				local recovered = null;
				foreach (vehicle, unused in AIVehicleList()) {
					if (this.FreightVehicleRecorded(vehicle) || !this.FreightVehicleMatches(f, vehicle) || !AIVehicle.IsStoppedInDepot(vehicle) ||
							AIVehicle.GetLocation(vehicle) != f.depot.tile || AIOrder.GetOrderCount(vehicle) != 0) continue;
					if (recovered != null) return;
					recovered = vehicle;
				}
				if (recovered == null) { AILog.Warning("Freight pilot: pending truck purchase could not be recovered."); return; }
				f.vehicle = recovered;
				f.purchase_pending = false;
			} else {
				if (!this.FreightEligible(f) || engine == null ||
						AICompany.GetBankBalance(AICompany.COMPANY_SELF) < AIEngine.GetPrice(engine) + 20000) return;
				local refit = AIEngine.GetCargoType(engine) != f.cargo;
				if (refit && AIVehicle.GetBuildWithRefitCapacity(f.depot.tile, engine, f.cargo) <= 0) {
					AILog.Warning("Freight pilot: tanker/truck refit has no usable cargo capacity."); return;
				}
				if (!this.FreightEligible(f)) return;
				f.purchase_pending = true;
				local vehicle = refit ? AIVehicle.BuildVehicleWithRefit(f.depot.tile, engine, f.cargo) :
					AIVehicle.BuildVehicle(f.depot.tile, engine);
				f.vehicle = AIVehicle.IsValidVehicle(vehicle) ? vehicle : -1;
				f.purchase_pending = false;
				if (!AIVehicle.IsValidVehicle(f.vehicle)) {
					AILog.Warning("Freight pilot: truck purchase failed: " + AIError.GetLastErrorString()); return;
				}
			}
		}
		if (!this.FreightEligible(f) || !this.FreightVehicleMatches(f, f.vehicle)) return;
		local count = AIOrder.GetOrderCount(f.vehicle);
		local mask = AIOrder.OF_LOAD_FLAGS | AIOrder.OF_UNLOAD_FLAGS;
		if (count < 0 || count > 2) return;
		if (count >= 1 && (AIStation.GetStationID(AIOrder.GetOrderDestination(f.vehicle, 0)) != source ||
				(AIOrder.GetOrderFlags(f.vehicle, 0) & mask) != AIOrder.OF_NONE)) return;
		if (count == 2 && (AIStation.GetStationID(AIOrder.GetOrderDestination(f.vehicle, 1)) != receiver ||
				(AIOrder.GetOrderFlags(f.vehicle, 1) & mask) != AIOrder.OF_NO_LOAD)) return;
		if (count == 0 && !AIOrder.AppendOrder(f.vehicle, f.source.tile, AIOrder.OF_NONE)) return;
		if (!this.FreightEligible(f) || AIStation.GetWarehouseFactionID(receiver) != f.faction ||
				!AIStation.WarehouseAcceptsCargo(receiver, f.cargo)) return;
		if (AIOrder.GetOrderCount(f.vehicle) == 1 && !AIOrder.AppendOrder(f.vehicle, f.receiver.tile, AIOrder.OF_NO_LOAD)) return;
		if (!this.FreightEligible(f) || AIStation.GetWarehouseFactionID(receiver) != f.faction ||
				!AIStation.WarehouseAcceptsCargo(receiver, f.cargo) || AIOrder.GetOrderCount(f.vehicle) != 2) return;
		if (AIVehicle.IsStoppedInDepot(f.vehicle) && !AIVehicle.StartStopVehicle(f.vehicle)) return;
		local state = AIVehicle.GetState(f.vehicle);
		if (state == AIVehicle.VS_STOPPED || state == AIVehicle.VS_CRASHED || state == AIVehicle.VS_INVALID) return;
		f.complete = true;
		AILog.Info("Freight pilot launched: " + AICargo.GetCargoLabel(f.cargo) + " to faction warehouse.");
	}

	function Start() {
		if (this.anchors == null) this.anchors = {};
		if (this.retained_services == null) this.retained_services = [];
		if (this.freight_routes == null) this.freight_routes = [];
		this.blocked = {};
		AILog.Info("Frontline Road Network AI v8: multi-approach industrial freight.");
		while (true) {
			local faction = AICompany.GetFactionID(AICompany.COMPANY_SELF);
			local capital = AICompany.GetFactionCapital(AICompany.COMPANY_SELF);
			if (faction <= 0 || !AIMap.IsValidTile(capital) || !AIRoad.IsRoadTypeAvailable(AIRoad.ROADTYPE_ROAD)) {
				AILog.Info("Freight pilot waiting: company needs a faction, valid capital and ordinary road type.");
				this.Sleep(1000);
				continue;
			}
			AIRoad.SetCurrentRoadType(AIRoad.ROADTYPE_ROAD);
			if (faction != this.faction || capital != this.capital) {
				this.faction = faction;
				this.capital = capital;
				this.anchors = {};
				this.blocked = {};
			}
			local towns = {};
			local root = null;
			foreach (id, value in AITownList()) {
				if (AITown.GetFactionID(id) != faction) continue;
				local centre = AITown.GetLocation(id);
				if (centre == capital) root = id;
				local anchor = this.FindAnchor(centre);
				if (anchor != AIMap.TILE_INVALID) towns[id] <- anchor;
			}
			if (root == null || !(root in towns)) { AILog.Info("Freight pilot waiting: capital has no permitted road anchor within 8 tiles."); this.Sleep(1000); continue; }
			/* A changed/missing anchor invalidates cached connectivity; rebuild from
			 * the capital, using existing roads without charging again. */
			local reset = !(root in this.anchors);
			foreach (id, anchor in this.anchors) {
				if (!(id in towns) || towns[id] != anchor || !this.IsRoad(anchor)) { reset = true; break; }
			}
			if (reset) {
				this.anchors = {};
				this.anchors[root] <- towns[root];
				this.blocked = {};
			}
			/* Give the initial strategic route first access to available cash. */
			this.PilotFreight(root);
			this.PilotService(root);
			if (AICompany.GetBankBalance(AICompany.COMPANY_SELF) < 20000) {
				AILog.Info("Road network: budget reserve reached.");
				this.Sleep(1000);
				continue;
			}
			local link = this.ChooseLink(towns);
			if (link == null) {
				this.blocked = {};
				this.Sleep(1000);
				continue;
			}
			local banned = {};
			local success = false;
			for (local attempt = 0; attempt < 3; attempt++) {
				if (!this.LinkEligible(link)) break;
				local path = this.FindPath(link.start, link.goal, banned);
				if (path == null) break;
				if (this.BuildPath(path, banned, link)) { success = true; break; }
				if (AICompany.GetBankBalance(AICompany.COMPANY_SELF) < 20000) break;
			}
			if (success && this.LinkEligible(link)) {
				this.anchors[link.id] <- link.goal;
				this.blocked = {};
				AILog.Info("Road network connected faction town " + link.id);
			} else {
				this.blocked[link.key] <- true;
				AILog.Warning("Road network link blocked or deferred: town " + link.id);
			}
			this.Sleep(success ? 50 : 250);
		}
	}
}
