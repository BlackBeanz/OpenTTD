/* SPDX-License-Identifier: GPL-2.0-only */
/* A bounded, opt-in experiment: connect affiliated towns to the capital road network.
 * Uses ordinary paid road commands, no demolition of buildings, no terrain alteration,
 * and no bridges or tunnels. Existing roads are preferred to new construction. */
class FrontlineRoadNetworkAI extends AIController {
	faction = 0;
	capital = -1;
	anchors = null;
	blocked = null;

	function Save() {
		return { faction = this.faction, capital = this.capital, anchors = this.anchors == null ? {} : this.anchors };
	}

	function Load(version, data) {
		if ("faction" in data && "capital" in data && "anchors" in data &&
				typeof data.faction == "integer" && typeof data.capital == "integer" && typeof data.anchors == "table") {
			this.faction = data.faction;
			this.capital = data.capital;
			this.anchors = data.anchors;
		}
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

	function BuildPath(path, banned) {
		for (local i = 1; i < path.len(); i++) {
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

	function Start() {
		if (this.anchors == null) this.anchors = {};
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
				local path = this.FindPath(link.start, link.goal, banned);
				if (path == null) break;
				if (this.BuildPath(path, banned)) { success = true; break; }
				if (AICompany.GetBankBalance(AICompany.COMPANY_SELF) < 20000) break;
			}
			if (success && AITown.GetFactionID(link.id) == this.faction &&
					AICompany.GetFactionID(AICompany.COMPANY_SELF) == this.faction &&
					AICompany.GetFactionCapital(AICompany.COMPANY_SELF) == this.capital) {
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
