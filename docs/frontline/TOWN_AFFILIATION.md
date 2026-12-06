# Town affiliation prototype (v0.0.2)

This branch introduces a single authoritative political_faction field on each Town. The town pool's normal creation, deletion and reset lifecycle manages that field. No global affiliation mirror is used; the earlier standalone registry remains a prototype for dynamic faction management.

Fixed experimental roster: Neutral (0), Northern Federation (1), Southern Republic (2). In the offline scenario editor, click a town name, then Faction to cycle the three values. The command checks game mode, networking, TownID and faction ID before mutation. During normal gameplay the town window displays non-neutral affiliation without changing infrastructure permissions or company ownership. There is no dynamic faction registry or strategic economy yet.

Save format: fork-local version 370; named CITY table field political_faction; earlier saves default to Neutral. Unknown faction values are rejected. This is a fork-specific change, not a promise of forward compatibility with upstream: review save version conflicts before upstream merges. Back up existing saves and use separate test save names.

## Windows verification
1. Fetch branch feature/town-affiliation; configure and build Release; regenerate language_files.
2. Run CTest with output on failure; the roster test is new.
3. Launch from build directory. Start Scenario Editor, create two towns, click Faction once in one town and twice in the other.
4. Save scenario under a new name, reload in editor, confirm both affiliations; start a game from scenario, save and reload, confirm both affiliations again.
5. Open a pre-change save copy and verify neutral default, normal gameplay and infrastructure. Delete/recreate a town in editor and confirm neutral default.
6. Record compiler, commit, test count and smoke-test results. Do not merge until checks pass.

Full-engine compilation, save/load and UI tests on this branch remain unverified.
