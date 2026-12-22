-- The party opcode of the field scripts (PRTYE): 255 keeps the members that the opcode doesn't name, only 254 is an
-- empty place. system.lua needs the whole engine to load, so the function is taken from its text.

local function party_env(party)
    local f = assert(io.open(SCRIPTS .. "/core/system.lua", "r"))
    local text = f:read("*a")
    f:close()
    local env = setmetatable({Party = {party[1], party[2], party[3]}}, {__index = _G})
    env.set_party = function(a, b, c) env.Party = {a, b, c} end
    local source = text:match("\nset_field_party = function%(.-\nend\n")
    assert(source, "can't find set_field_party")
    local chunk = assert(loadstring(source))
    setfenv(chunk, env)
    chunk()
    return env
end

local function result(env)
    return env.Party[1], env.Party[2], env.Party[3]
end

test("naming two members keeps the third in the place that is left", function()
    local env = party_env({0, 3, 2})
    env.set_field_party(0, 3, 255)
    local a, b, c = result(env)
    eq(a, 0) eq(b, 3) eq(c, 2)
end)

test("a member that is named moves and the others fill the free places", function()
    local env = party_env({0, 1, 2})
    env.set_field_party(0, 3, 255)
    local a, b, c = result(env)
    eq(a, 0) eq(b, 3) eq(c, 1)
end)

test("254 is an empty place", function()
    local env = party_env({0, 3, 2})
    env.set_field_party(0, 3, 254)
    local a, b, c = result(env)
    eq(a, 0) eq(b, 3) eq(c, nil)
end)

test("a party with no members that are named is replaced", function()
    local env = party_env({0, 3, 2})
    env.set_field_party(4, 5, 6)
    local a, b, c = result(env)
    eq(a, 4) eq(b, 5) eq(c, 6)
end)

test("the leftovers fill 255 in order", function()
    local env = party_env({0, 1, 2})
    env.set_field_party(255, 255, 3)
    local a, b, c = result(env)
    eq(a, 0) eq(b, 1) eq(c, 3)
end)

test("the names of the dialogs are updated when a character joins with its own record", function()
    local f = assert(io.open(SCRIPTS .. "/core/system.lua", "r"))
    local text = f:read("*a")
    f:close()
    local exported = 0
    local env = setmetatable({
        Characters = {[6] = {name = "Cloud", enabled = true, locked = false}},
        Game = {RecruitRecords = {[6] = {name = "Cait Sith"}}},
        export_character_names = function() exported = exported + 1 end,
    }, {__index = _G})
    env.Characters.recalculate_stats = function() end
    local source = text:match("\nCharacters%.load_recruit_record = function%(.-\nend\n")
    assert(source, "can't find load_recruit_record")
    local copy = text:match("\nlocal function copy_table%(.-\nend\n")
    assert(copy, "can't find copy_table")
    local chunk = assert(loadstring(copy .. source))
    setfenv(chunk, env)
    chunk()
    env.Characters.load_recruit_record(6)
    eq(env.Characters[6].name, "Cait Sith")
    eq(exported, 1)
end)

test("the variables 9 to 11 of the bank 3 mirror the party, 255 for an empty place", function()
    local f = assert(io.open(SCRIPTS .. "/core/system.lua", "r"))
    local text = f:read("*a")
    f:close()
    local sets
    local env = setmetatable({
        Party = {[1] = 2, [3] = 8},
        Banks = {[3] = {}},
        text_manager = {set_party = function(_, a, b, c) sets = {a, b, c} end},
    }, {__index = _G})
    local source = text:match("\nexport_party_members = function%(.-\nend\n")
    assert(source, "can't find export_party_members")
    local chunk = assert(loadstring(source))
    setfenv(chunk, env)
    chunk()
    env.export_party_members()
    eq(env.Banks[3][9], 2) eq(env.Banks[3][10], 255) eq(env.Banks[3][11], 8)
end)
