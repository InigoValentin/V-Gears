# Tests of the Lua scripts of the game (data/engine), run with LuaJIT, the VM the engine uses. Not built: they are only
# registered in CTest. Add a spec file to specs/ and list it here (there is no globbing for the specs).
find_program(VGEARS_LUAJIT_EXECUTABLE NAMES luajit luajit-2.1 luajit-2.0)
if(NOT VGEARS_LUAJIT_EXECUTABLE)
    message(WARNING "luajit was not found, the Lua tests are not registered (apt install luajit)")
    return()
endif()

set(VGEARS_LUA_SPECS
    specs/scripts_load.lua
    specs/menu_helpers.lua
    specs/field_map_change.lua
    specs/bank_bits.lua
    specs/field_party.lua
    specs/character_abilities.lua
    specs/battle_ai_lists.lua
    specs/battle_calculation.lua
    specs/battle_formulas.lua
    specs/battle_start.lua
    specs/battle_enemies.lua
    specs/battle_windows.lua
    specs/battle_imprisoned.lua
    specs/battle_forms.lua
    specs/battle_slots.lua
    specs/battle_results.lua
    specs/highway.lua
    specs/snowboard.lua
    specs/exchange_menu.lua
    specs/shop_menu.lua
)

# Every Lua file of data/, for the test that checks that they parse. A list is written because Lua can't list folders.
file(GLOB_RECURSE _lua_files CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/data/*.lua")
list(SORT _lua_files)
string(REPLACE ";" "\n" _lua_list "${_lua_files}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/lua-files.txt" "${_lua_list}\n")

set(_specs)
foreach(_spec IN LISTS VGEARS_LUA_SPECS)
    list(APPEND _specs "${CMAKE_CURRENT_SOURCE_DIR}/${_spec}")
endforeach()
add_test(NAME v-gears-lua-tests
    COMMAND ${VGEARS_LUAJIT_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/run.lua ${PROJECT_SOURCE_DIR} ${_specs})
set_tests_properties(v-gears-lua-tests PROPERTIES
    ENVIRONMENT "VGEARS_LUA_FILES=${CMAKE_CURRENT_BINARY_DIR}/lua-files.txt")
