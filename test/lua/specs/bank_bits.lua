-- The bit helpers of the banks: a byte goes from 0 to 255, so a variable that has all its bits set can still be read and
-- written. system.lua needs the whole engine to load, so the helpers are taken from its text.

local function helpers()
    local f = assert(io.open(SCRIPTS .. "/core/system.lua", "r"))
    local text = f:read("*a")
    f:close()
    local env = setmetatable({Banks = {COUNT = 15, SIZE = 255, [11] = {}}}, {__index = _G})
    for _, name in ipairs({"get_byte_nth_bit", "set_byte_nth_bit", "get_bank_bit", "set_bank_bit"}) do
        local source = text:match("\nfunction " .. name .. "%(.-\nend\n")
        assert(source, "can't find " .. name)
        local chunk = assert(loadstring(source))
        setfenv(chunk, env)
        chunk()
    end
    return env
end

test("the bits of a byte that is 255 can be read", function()
    local env = helpers()
    for bit = 0, 7 do eq(env.get_byte_nth_bit(255, bit), 1) end
end)

test("a bit can be cleared in a byte that is 255", function()
    local env = helpers()
    eq(env.set_byte_nth_bit(255, 6, 0), 191)
    eq(env.set_byte_nth_bit(254, 0, 1), 255)
end)

test("a bank bit can be set until the byte is full and read after that", function()
    local env = helpers()
    env.Banks[11][106] = 127
    env.set_bank_bit(11, 106, 7, 1)
    eq(env.Banks[11][106], 255)
    eq(env.get_bank_bit(11, 106, 7), 1)
    eq(env.get_bank_bit(11, 106, 0), 1)
end)

test("a byte over 255 is refused", function()
    local env = helpers()
    eq(env.get_byte_nth_bit(256, 0), 0)
    eq(env.set_byte_nth_bit(256, 0, 1), 256)
end)

-- The key items are the bits of the bank 1 from the address 64, as the field scripts set them (the harp is the bit 3 of
-- the address 67). data.lua is taken from its text, with the helpers above.
local function key_items()
    local env = helpers()
    env.Banks[1] = {}
    for a = 0, 255 do env.Banks[1][a] = 0 end
    env.Inventory = {}
    local f = assert(io.open(SCRIPTS .. "/core/data.lua", "r"))
    local text = f:read("*a")
    f:close()
    local source = text:match("\nInventory%.KEY_BANK = 1.-\n}%)\n")
    assert(source, "can't find the key items")
    local chunk = assert(loadstring(source))
    setfenv(chunk, env)
    chunk()
    return env
end

test("a key item that a script gives with a bit is in the inventory", function()
    local env = key_items()
    eq(env.Inventory.key[27], false)
    env.set_bank_bit(1, 67, 3, 1)
    eq(env.Inventory.key[27], true)
    eq(env.Inventory.key[26], false)
end)

test("a key item that is added sets its bit, and removing it clears it", function()
    local env = key_items()
    env.Inventory.key[0] = true
    eq(env.get_bank_bit(1, 64, 0), 1)
    env.Inventory.key[0] = false
    eq(env.get_bank_bit(1, 64, 0), 0)
end)
