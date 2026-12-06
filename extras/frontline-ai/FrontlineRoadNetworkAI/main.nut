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

	function Save() {
		return { faction = this.faction, capital = this.capital, anchors = this.anchors == null ? {} : this.anchors, service = this.service, retained_services = this.retained_services == null ? [] : this.retained_services };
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

	function Start() {
		if (this.anchors == null) this.anchors = {};
		if (this.retained_services == null) this.retained_services = [];
		this.blocked = {};
		while (true) {
			local faction = AICompany.GetFactionID(AICompany.COMPANY_SELF);
			local capital = AICompany.GetFactionCapital(AICompany.COMPANY_SELF);
			if (faction <= 0 || !AIMap.IsValidTile(capital) || !AIRoad.IsRoadTypeAvailable(AIRoad.ROADTYPE_ROAD)) {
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
			if (root == null || !(root in towns)) { this.Sleep(1000); continue; }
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
