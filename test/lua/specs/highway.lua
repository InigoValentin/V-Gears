local function load()
    local env = sandbox({"minigame/highway.lua"})
    env.Banks = {[11] = {}, [12] = {[109] = 0}}
    return env
end

test("the story results scale the HP of the characters, keeping at least 1", function()
    local env = load()
    env.Characters = {}
    for id = 0, 4 do
        env.Characters[id] = {stats = {hp = {current = 1000}}}
    end
    env.Highway.apply_story_results({[0] = 800, [1] = 400, [2] = 0, [3] = 794, [4] = 800}, 800)
    eq(env.Characters[0].stats.hp.current, 1000)
    eq(env.Characters[1].stats.hp.current, 500)
    eq(env.Characters[2].stats.hp.current, 1)
    eq(env.Characters[3].stats.hp.current, 992)
end)

test("the arcade results store the score and keep the best one", function()
    local env = load()
    env.Highway.apply_arcade_results(5500)
    eq(env.Banks[12][107], 5500)
    eq(env.Banks[11][107], 124)
    eq(env.Banks[11][108], 21)
    env.Highway.apply_arcade_results(500)
    eq(env.Banks[12][107], 500)
    eq(env.Banks[12][109], 5500)
end)
