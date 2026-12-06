/* SPDX-License-Identifier: GPL-2.0-only */
/* One bounded, deterministic civilian infrastructure bootstrap near a faction capital.
 * All construction goes through normal NoAI commands and uses the company's budget. */
class FrontlineCapitalAI extends AIController {
	stage = 0;
	spur = -1;
	outer = -1;
	facility = -1;

	function Save() {
		return { stage = this.stage, spur = this.spur, outer = this.outer, facility = this.facility };
	}

	function Load(version, data) {
		if ("stage" in data && "spur" in data && "outer" in data &&
				typeof data.stage == "integer" && typeof data.spur == "integer" && typeof data.outer == "integer" &&
				data.stage >= 0 && data.stage <= 4) {
			this.stage = data.stage;
			this.spur = data.spur;
			this.outer = data.outer;
			if ("facility" in data && typeof data.facility == "integer") this.facility = data.facility;
		}
	}

	function Offset(tile, dx, dy) {
		local x = AIMap.GetTileX(tile) + dx;
		local y = AIMap.GetTileY(tile) + dy;
		if (x < 0 || y < 0 || x >= AIMap.GetMapSizeX() - 1 || y >= AIMap.GetMapSizeY() - 1) return AIMap.TILE_INVALID;
		local t = AIMap.GetTileIndex(x, y);
		return AIMap.IsValidTile(t) ? t : AIMap.TILE_INVALID;
	}

	function ClearSite(tile) {
		return AIMap.IsValidTile(tile) && AITile.IsBuildable(tile) &&
			!AIRoad.IsRoadTile(tile) && !AITile.IsWaterTile(tile);
	}

	function Nearby(capital) {
		local result = [];
		for (local radius = 1; radius <= 12; radius++) {
			for (local dx = -radius; dx <= radius; dx++) {
				for (local dy = -radius; dy <= radius; dy++) {
					if (abs(dx) + abs(dy) != radius) continue;
					local tile = this.Offset(capital, dx, dy);
					if (tile != AIMap.TILE_INVALID) result.append(tile);
				}
			}
		}
		return result;
	}

	function BuildHQ(capital) {
		if (AIMap.IsValidTile(AICompany.GetCompanyHQ(AICompany.COMPANY_SELF))) return true;
		foreach (tile in this.Nearby(capital)) {
			if (!this.ClearSite(tile) || !this.ClearSite(this.Offset(tile, 1, 0)) ||
					!this.ClearSite(this.Offset(tile, 0, 1)) || !this.ClearSite(this.Offset(tile, 1, 1))) continue;
			if (AICompany.BuildCompanyHQ(tile)) return true;
		}
		return false;
	}

	function BuildSpur(capital) {
		foreach (anchor in this.Nearby(capital)) {
			if (!AIRoad.IsRoadTile(anchor)) continue;
			foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
				local first = this.Offset(anchor, d[0], d[1]);
				local last = this.Offset(anchor, 2*d[0], 2*d[1]);
				if (!this.ClearSite(first) || !this.ClearSite(last)) continue;
				if (AIRoad.BuildRoad(anchor, last) &&
						AIRoad.AreRoadTilesConnected(anchor, first) && AIRoad.AreRoadTilesConnected(first, last)) {
					this.spur = first;
					this.outer = last;
					return true;
				}
			}
		}
		return false;
	}

	function BuildFacility(front, depot) {
		if (!AIMap.IsValidTile(front) || !AIRoad.IsRoadTile(front)) return false;
		if (AIMap.IsValidTile(this.facility)) {
			local existing = depot ? AIRoad.IsRoadDepotTile(this.facility) : AIRoad.IsRoadStationTile(this.facility);
			if (existing && AITile.GetOwner(this.facility) == AICompany.ResolveCompanyID(AICompany.COMPANY_SELF)) {
				if (!AIRoad.AreRoadTilesConnected(front, this.facility)) AIRoad.BuildRoad(front, this.facility);
				return AIRoad.AreRoadTilesConnected(front, this.facility) && AIRoad.AreRoadTilesConnected(this.facility, front);
			}
			this.facility = AIMap.TILE_INVALID;
		}
		foreach (d in [[1,0],[-1,0],[0,1],[0,-1]]) {
			local tile = this.Offset(front, d[0], d[1]);
			if (!this.ClearSite(tile)) continue;
			this.facility = tile;
			local built = depot ? AIRoad.BuildRoadDepot(tile, front) :
				AIRoad.BuildRoadStation(tile, front, AIRoad.ROADVEHTYPE_BUS, AIStation.STATION_NEW);
			if (built) {
				/* A depot/station needs a road connection from its entrance. */
				if (!AIRoad.AreRoadTilesConnected(front, tile)) AIRoad.BuildRoad(front, tile);
				return AIRoad.AreRoadTilesConnected(front, tile) && AIRoad.AreRoadTilesConnected(tile, front);
			}
			this.facility = AIMap.TILE_INVALID;
		}
		return false;
	}

	function Start() {
		while (true) {
			if (this.stage >= 4) { this.Sleep(1000); continue; }
			local capital = AICompany.GetFactionCapital(AICompany.COMPANY_SELF);
			if (!AIMap.IsValidTile(capital)) {
				AILog.Info("Waiting for faction affiliation and a valid capital.");
				this.Sleep(1000);
				continue;
			}
			if (!AIRoad.IsRoadTypeAvailable(AIRoad.ROADTYPE_ROAD)) {
				this.Sleep(1000);
				continue;
			}
			AIRoad.SetCurrentRoadType(AIRoad.ROADTYPE_ROAD);
			local success = false;
			switch (this.stage) {
				case 0: success = this.BuildHQ(capital); break;
				case 1: success = this.BuildSpur(capital); break;
				case 2: success = this.BuildFacility(this.spur, true); break;
				case 3: success = this.BuildFacility(this.outer, false); break;
			}
			if (success) {
				this.stage++;
				this.facility = AIMap.TILE_INVALID;
				AILog.Info("Capital infrastructure stage completed: " + this.stage);
			} else {
				AILog.Warning("Capital infrastructure stage blocked: " + this.stage);
			}
			this.Sleep(success ? 50 : 1000);
		}
	}
}
