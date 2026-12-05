# Faction registry prototype

This isolated header-only C++20 prototype is not yet wired into OpenTTD. It provides explicit independent political identities, neutral affiliation, town registration/removal, and validated affiliation changes. Its ordered containers support deterministic state. TownKey is a temporary standalone adapter key; live engine TownID validation and lifecycle hooks are required. Faction deletion, names/colors, company mapping, UI, persistence and networking are not implemented.

From the repository root, run the standalone assertions (do not define NDEBUG):

```sh
c++ -std=c++20 -Wall -Wextra -Werror -pedantic -Isrc/strategy src/strategy/tests/faction_test.cpp -o /tmp/frontline-faction-test
/tmp/frontline-faction-test
```

The standalone source compiled and passed using GCC 14.2.0 with the flags above; the tested files matched the GitHub blob hashes. Catch2 equivalents are registered in src/tests/CMakeLists.txt. Run the full engine build and CTest after establishing the baseline in issue #3; the new Catch2 tests have not yet been compiled or run. Runtime integration and regression testing remain pending.
