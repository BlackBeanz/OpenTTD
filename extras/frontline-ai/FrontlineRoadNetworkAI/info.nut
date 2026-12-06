/* SPDX-License-Identifier: GPL-2.0-only */
class FrontlineRoadNetworkInfo extends AIInfo {
	function GetAuthor() { return "Frontline Logistics"; }
	function GetName() { return "Frontline Road Network AI"; }
	function GetShortName() { return "FLRN"; }
	function GetDescription() { return "Capital-rooted road networks with politically adaptive pilot passenger services."; }
	function GetVersion() { return 3; }
	function GetDate() { return "2026-12-05"; }
	function GetAPIVersion() { return "17"; }
	function CreateInstance() { return "FrontlineRoadNetworkAI"; }
	function UseAsRandomAI() { return false; }
	function GetMinVersionToLoad() { return 1; }
}
RegisterAI(FrontlineRoadNetworkInfo());
