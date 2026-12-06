/* SPDX-License-Identifier: GPL-2.0-only */
class FrontlineCapitalInfo extends AIInfo {
	function GetAuthor() { return "Frontline Logistics"; }
	function GetName() { return "Frontline Capital AI"; }
	function GetShortName() { return "FLCA"; }
	function GetDescription() { return "Capital-based infrastructure bootstrap for the Frontline Logistics fork."; }
	function GetVersion() { return 1; }
	function GetDate() { return "2026-12-05"; }
	function GetAPIVersion() { return "17"; }
	function CreateInstance() { return "FrontlineCapitalAI"; }
	function UseAsRandomAI() { return false; }
	function GetMinVersionToLoad() { return 1; }
}
RegisterAI(FrontlineCapitalInfo());
