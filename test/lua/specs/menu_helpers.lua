local function helpers() return sandbox({"menu/menu_helpers.lua"}).UiContainer end

test("pad_value pads with spaces on the left", function()
    local ui = helpers()
    eq(ui.pad_value(5, 3), "  5")
    eq(ui.pad_value(123, 3), "123")
    eq(ui.pad_value("ab", 4), "  ab")
end)

test("pad_value doesn't cut a value that is longer", function()
    eq(helpers().pad_value(12345, 3), "12345")
end)

test("zero_pad_value pads with zeros on the left", function()
    local ui = helpers()
    eq(ui.zero_pad_value(7, 3), "007")
    eq(ui.zero_pad_value(0, 2), "00")
    eq(ui.zero_pad_value(1000, 2), "1000")
end)
