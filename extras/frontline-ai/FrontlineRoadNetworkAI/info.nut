/* SPDX-License-Identifier: GPL-2.0-only */
class FrontlineRoadNetworkInfo extends AIInfo {
	function GetAuthor() { return "Frontline Logistics"; }
	function GetName() { return "Frontline Road Network AI"; }
	function GetShortName() { return "FLRN"; }
	function GetDescription() { return "Capital-rooted road networks with politically adaptive passenger services and multiple resource-driven strategic freight routes with industrial road spurs."; }
	function GetVersion() { return 7; }
	function GetDate() { return "2026-12-06"; }
	function GetAPIVersion() { return "17"; }
	function CreateInstance() { return "FrontlineRoadNetworkAI"; }
	function UseAsRandomAI() { return false; }
	function GetMinVersionToLoad() { return 1; }
}
RegisterAI(FrontlineRoadNetworkInfo());
