---
description: "Use when writing, adding, or fixing tests in the test/ directory. Covers Boost.Test conventions, registering test sources in the CMakeLists.txt of their folder, and running the v-gears-tests suite."
applyTo: "test/**"
---

# V-Gears Testing Conventions

- Tests use Boost.Test with dynamic linking (`BOOST_TEST_DYN_LINK`); the suite builds as the `v-gears-tests` target and is registered with CTest.
- Test files mirror the path of the code under test (`test/formats/model/AFile.cpp` tests `src/formats/model/AFile.cpp`). Follow this existing convention for placement.
- Every new test source file must be added manually to the `CMakeLists.txt` of its folder, with `vgears_tests()` (or `vgears_installer_tests()` for the tests of the installer logic) — there is no globbing. A new folder also needs an `add_subdirectory()` in its parent.
- RTTI (`dynamic_cast`, `typeid`) is allowed in tests even though production code avoids it.
- Never use original game data in tests. Construct binary fixtures in-code (byte buffers, temp files) instead.

## Running

```bash
cmake --build build --target v-gears-tests -j$(nproc)
ctest --test-dir build --output-on-failure
```

The test binary can also be run directly from the build output directory to filter individual test cases.

## Lua script tests

- The scripts in `data/engine/scripts` are tested with LuaJIT, in `test/lua/`. `run.lua` is the runner, each file of `test/lua/specs/` is a spec, and the specs are listed in `test/lua/CMakeLists.txt` (no globbing). CTest runs them all as `v-gears-lua-tests`. Needs the `luajit` program (`apt install luajit`).
- A spec registers tests with `test(name, function)` and checks with `eq`, `same`, `near`, `truthy`, `falsy` and `raises`. `sandbox({"core/data.lua", ...})` returns a fresh table of globals with those scripts loaded in it (paths relative to `data/engine/scripts`), so ask for one in each test.
- The scripts that the installer writes (`data/game/...`) don't exist in the repository: build the data a test needs by hand in the test.
- A new Lua file that doesn't parse fails `scripts_load.lua`. The ones that are already broken and unused are in `known_broken.txt`.
- Run them directly with `luajit test/lua/run.lua . test/lua/specs/<spec>.lua` (set `VGEARS_LUA_FILES` to a file with the list of Lua files for `scripts_load.lua`).
