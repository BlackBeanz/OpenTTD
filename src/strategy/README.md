# Faction registry prototype

This isolated header-only C++20 prototype is not yet wired into OpenTTD. It provides explicit independent political identities, neutral affiliation, town registration/removal, and validated affiliation changes. Its ordered containers support deterministic state. TownKey is a temporary standalone adapter key; live engine TownID validation and lifecycle hooks are required. Faction deletion, names/colors, company mapping, UI, persistence and networking are not implemented.

From the repository root, run the standalone assertions (do not define NDEBUG):

```sh
c++ -std=c++20 -Wall -Wextra -Werror -pedantic -Isrc/strategy src/strategy/tests/faction_test.cpp -o /tmp/frontline-faction-test
/tmp/frontline-faction-test
```

The equivalent standalone source compiled and passed using GCC 14.2.0. Full OpenTTD build, integration and regression tests remain pending. Migrate these assertions to the existing engine test harness and register source files in CMake once the baseline is verified.
