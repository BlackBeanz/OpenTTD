/* SPDX-License-Identifier: GPL-2.0-only */
class FrontlineRoadNetworkInfo extends AIInfo {
	function GetAuthor() { return "Frontline Logistics"; }
	function GetName() { return "Frontline Road Network AI"; }
	function GetShortName() { return "FLRN"; }
	function GetDescription() { return "Capital-rooted road networks with politically adaptive passenger services and a pilot strategic coal route."; }
	function GetVersion() { return 4; }
	function GetDate() { return "2026-12-06"; }
	function GetAPIVersion() { return "17"; }
	function CreateInstance() { return "FrontlineRoadNetworkAI"; }
	function UseAsRandomAI() { return false; }
	function GetMinVersionToLoad() { return 1; }
}
RegisterAI(FrontlineRoadNetworkInfo());
