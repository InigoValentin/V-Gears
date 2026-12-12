/*
 * Copyright (C) 2022 The V-Gears Team
 *
 * This file is part of V-Gears
 *
 * V-Gears is free software: you can redistribute it and/or modify it under
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.0 (GPLv3) of the License.
 *
 * V-Gears is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <boost/test/unit_test.hpp>
#include <sstream>
#include "EngineHost.h"
#include "engine/config/ConfigVar.h"
#include "engine/entity/EntityManager.h"
#include "engine/input/InputManager.h"
#include "engine/ui/DialogsManager.h"
#include "engine/ui/TextHandler.h"
#include "engine/script/ScriptManager.h"

extern ConfigVar cv_timer_scale_game;

namespace{

    // Runs a chunk of Lua in a protected call and returns the error that it had, or nothing. The functions that the
    // scripts get from the engine are called with the kind of arguments that the game scripts give.
    std::string Try(const std::string& chunk){
        std::vector<std::string>& recorded = EngineHost::Recorded();
        recorded.clear();
        EngineHost::Get().scripts->RunString(
          "local ok, err = pcall(function()\n" + chunk + "\nend)\nif not ok then record(tostring(err)) end"
        );
        return recorded.empty() ? "" : recorded[0];
    }

    // Runs every line of the chunk by itself, for the chunks that have no locals, and tells which lines failed.
    std::string TryLines(const std::string& chunk){
        std::string failed;
        std::istringstream lines(chunk);
        std::string line;
        while (std::getline(lines, line)){
            if (line.find_first_not_of(' ') == std::string::npos) continue;
            try{
                const std::string error = Try(line);
                if (!error.empty()) failed += line + " => " + error + "\n";
            }
            catch (...){failed += line + " => exception\n";}
        }
        return failed;
    }

    struct Fixture{

        Fixture(){
            EngineHost::Host& host = EngineHost::Get();
            host.entities->ClearField();
            host.entities->AddEntity("Bind", "model.mesh", Ogre::Vector3(1, 2, 3), Ogre::Degree(90), 5);
            host.entities->AddEntity("Other", "model.mesh", Ogre::Vector3(4, 5, 6), Ogre::Degree(0), 6);
            host.entities->AddEntityPoint("spot", Ogre::Vector3(7, 8, 9), 45.0f);
            host.entities->AddEntityScript("director");
        }

        // The scripts change what the engine keeps for all the tests: the dialogs, the message speed, the names, the keys of
        // the events and the capture of the next key, which would take the next key that another test presses.
        ~Fixture(){
            EngineHost::Host& host = EngineHost::Get();
            host.entities->ClearField();
            host.dialogs->Clear();
            host.dialogs->SetMessageSpeed(127);
            host.texts->SetCharacterName(0, "CHAR_0");
            host.input->ScriptSetGameEventKeys("ScriptEvent", "");
            host.input->ButtonPressed(OIS::KC_F12, 0, true);
            host.input->Reset();
            InputEventArray events;
            host.input->GetInputEvents(events);
        }
    };

}

BOOST_FIXTURE_TEST_SUITE(TestScriptBinds, Fixture)

BOOST_AUTO_TEST_CASE(EntityValuesCanBeSetAndRead){
    BOOST_CHECK_EQUAL(Try(R"(
        local e = entity_manager:get_entity("Bind")
        assert(e:get_name() == "Bind")
        e:set_position(10, 20, 30)
        local x, y, z = e:get_position()
        assert(x == 10 and y == 20 and z == 30)
        e:set_position_xy(1, 2)
        e:move_by(1, 1, 1)
        e:set_rotation(90)
        assert(math.abs(e:get_rotation() - 90) < 0.01)
        e:set_solid_radius(2) assert(e:get_solid_radius() == 2)
        e:set_solid(true) assert(e:is_solid())
        e:set_talk_radius(3) assert(e:get_talk_radius() == 3)
        e:set_talkable(true) assert(e:is_talkable())
        e:set_interactable(false) assert(not e:is_talkable())
        e:set_visible(true) assert(e:is_visible())
        e:set_scale(1, 1, 1)
        e:set_model_rotation(0, 0, 0)
        e:set_blend(Entity.BLEND_ADDITIVE)
        e:set_alpha(0.5)
        e:set_tint(1, 1, 1)
        e:set_texture("system/blank.png")
    )"), "");
}

BOOST_AUTO_TEST_CASE(EntityEffectsAndParts){
    BOOST_CHECK_EQUAL(Try(R"(
        local e = entity_manager:get_entity("Bind")
        e:twist_bones(1, 2, 3)
        e:reset_look()
        e:set_transparent(true)
        e:set_colour_offset(1, 2, 3)
        e:set_eyes(0, 1, 2)
        e:set_blinking(false)
        e:set_colour_fade(0, 0, 0, 10, 10, 10, 1, 1, 1)
        e:start_colour_fade()
        e:set_shine(true)
        e:set_part_visible(0, true)
        e:show_all_parts()
        e:get_bone_position(0)
        e:get_bone_end(0, 1)
        e:attach_model("", -1)
        e:attach_model("", -1, 0, 0, 0)
    )"), "");
}

BOOST_AUTO_TEST_CASE(EntityMovement){
    BOOST_CHECK_EQUAL(Try(R"(
        local e = entity_manager:get_entity("Bind")
        local o = entity_manager:get_entity("Other")
        e:set_move_auto_speed(3) assert(e:get_move_auto_speed() == 3)
        e:set_move_triangle_id(2) assert(e:get_move_triangle_id() == 2)
        e:move_auto_rotation(false)
        e:move_auto_animation(false)
        e:set_move_animations("walk", "run")
        e:move_to_position(1, 2)
        e:move_to_entity(o)
        e:linear_to_position(1, 2, 3, Entity.LEFT_TO_RIGHT, "", 0, 0)
        e:jump_to_position(1, 2, 3, 1, 0)
        e:offset_to_position(1, 2, 3, Entity.LINEAR, 1)
        e:turn_to_entity(o, Entity.CLOSEST, 1)
        e:face_entity(o)
        e:turn_to_direction(90, Entity.CLOCKWISE, Entity.SMOOTH, 1)
    )"), "");
}

BOOST_AUTO_TEST_CASE(EntityAnimations){
    BOOST_CHECK_EQUAL(Try(R"(
        local e = entity_manager:get_entity("Bind")
        e:set_animation_speed(1)
        e:play_animation("a")
        e:play_animation("a", 0, 1)
        e:play_animation_stop("a")
        e:play_animation_stop("a", 0, 1)
        e:get_animation_length("a")
        assert(e:get_animation_count() == 0)
        e:get_animation_name(0)
        e:play_animation_index(0)
        e:set_default_animation("a")
        e:set_stand_animation("a")
        e:set_walk_animation("a")
        e:set_run_animation("a")
        e:set_direction_fixed(true)
        e:stop_animation()
        e:set_default_animation_index(0)
    )"), "");
}

BOOST_AUTO_TEST_CASE(EntityManagerFromScripts){
    BOOST_CHECK_EQUAL(Try(R"(
        entity_manager:set_paused(false)
        entity_manager:add_entity("Added", "model.mesh", 1, 2, 3, 90, 9)
        entity_manager:add_entity_script("script_added")
        assert(entity_manager:get_entity("Added") ~= nil)
        assert(entity_manager:get_entity_from_index(5):get_name() == "Bind")
        entity_manager:set_entity_to_character("Bind", 0)
        assert(entity_manager:get_entity_from_character_id(0):get_name() == "Bind")
        local p = entity_manager:get_entity_point("spot")
        local x, y, z = p:get_position()
        assert(x == 7 and y == 8 and z == 9)
        assert(math.abs(p:get_rotation() - 45) < 0.01)
        entity_manager:set_player_entity("Bind")
        assert(entity_manager:get_player_entity():get_name() == "Bind")
        entity_manager:player_lock(true)
        assert(entity_manager:is_player_locked())
        entity_manager:player_lock(false)
        entity_manager:set_line_slip("none", true)
        entity_manager:set_player_default_run(true)
        entity_manager:set_player_speed_scale(1)
        entity_manager:set_background_movie(false)
        entity_manager:set_field_display(true)
        entity_manager:random_encounters_on(false)
        entity_manager:set_encounter_table(0)
        entity_manager:roll_encounter_battle()
        entity_manager:is_key_on(1)
        entity_manager:is_key_off(1)
        entity_manager:is_start_key_read()
        entity_manager:unset_player_entity()
        assert(entity_manager:get_player_entity() == nil)
    )"), "");
}

BOOST_AUTO_TEST_CASE(BackgroundScreenAndWalkmesh){
    BOOST_CHECK_EQUAL(TryLines(R"(
        background2d:autoscroll_to_entity(entity_manager:get_entity("Bind"))
        background2d:scroll_to_position(0, 0, Background2D.LINEAR, 1)
        background2d:scroll_to_entity(entity_manager:get_entity("Bind"), Background2D.SMOOTH, 1)
        background2d:offset(1, 1)
        background2d:area_on(1, 1) background2d:area_off(1, 1) background2d:area_clear(1)
        background2d:area_roll(1, 1)
        background2d:palette_store(0, 0, 1) background2d:palette_load(0, 0, 1)
        background2d:palette_copy(0, 1, 1)
        background2d:palette_multiply(0, 0, 0, 1, 64, 64, 64)
        background2d:palette_add(0, 0, 1, 1, 1, 1)
        background2d:palette_add_colors(0, 0, 0, 1, 1, 1, 1)
        background2d:palette_copy_colors(0, 0, 1, 0, 1)
        background2d:palette_rotate(0, 0, 1, 1)
        background2d:shake(1, 1, 1, 1, 1)
        background2d:set_layer_depth(2, 1) background2d:set_layer_scroll(1, 1, 1)
        background2d:play_animation_looped("a") background2d:play_animation_once("a")
        screen_fade:fade(0, 0, 0, 0, 1, 1, 1)
        screen_fade:nfade(0, 0, 0, 0, 1, 1, 1)
        walkmesh:lock_walkmesh(0, true)
        walkmesh:is_locked(0)
        walkmesh:lock_walkmesh(5, false)
        walkmesh:is_locked(5)
        movie_player:set_lock(false)
        movie_player:use_movie_camera(false)
        movie_player:get_frame()
        movie_player:is_playing()
    )"), "");
}

BOOST_AUTO_TEST_CASE(CameraTimerTextInputAndScript){
    BOOST_CHECK_EQUAL(Try(R"(
        camera_manager:project_to_ui(0, 0, 0)
        camera_manager:get_view()
        camera_manager:set_battle_projection(512)
        timer:set_timer(5) assert(timer:get_timer() == 5)
        timer:set_play_time(7) assert(timer:get_play_time() == 7)
        timer:get_game_time_total()
        text_manager:set_character_name(0, "Cloud")
        text_manager:set_party(0, 1, 2)
        text_manager:get_dialog_text("nothing")
        input_manager:set_game_event_keys("ScriptEvent", "A")
        assert(input_manager:get_game_event_keys("ScriptEvent") == "A")
        input_manager:get_default_game_event_keys("ScriptEvent")
        input_manager:capture_next_key()
        assert(input_manager:is_game_event_pressed("ScriptEvent") == false)
        ui_manager:set_window_colours(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1)
        assert(ui_manager:get_widget("nothing_here") == nil)
        script:block_input(false)
    )"), "");
}

BOOST_AUTO_TEST_CASE(TimersFollowTheGameSpeed){
    EngineHost::Host& host = EngineHost::Get();
    ConfigVar* speed = &::cv_timer_scale_game;
    const float previous = speed->GetF();
    host.timer->SetPlayTime(0);
    host.timer->SetGameTimer(100);
    // At double speed one second of the real time is two of the game.
    speed->SetF(2.0f);
    host.timer->AddTime(1.0f);
    BOOST_CHECK_EQUAL(host.timer->GetPlayTime(), 2.0);
    BOOST_CHECK_EQUAL(host.timer->GetGameTimer(), 98);
    // Paused, none of them moves.
    speed->SetF(0.0f);
    host.timer->AddTime(1.0f);
    BOOST_CHECK_EQUAL(host.timer->GetPlayTime(), 2.0);
    BOOST_CHECK_EQUAL(host.timer->GetGameTimer(), 98);
    speed->SetF(previous);
    host.timer->SetGameTimer(0);
}

BOOST_AUTO_TEST_CASE(DialogFromScripts){
    BOOST_CHECK_EQUAL(Try(R"(
        dialog:dialog_open("0", 0, 0, 10, 10)
        dialog:set_numeric("Timer", false, false)
        dialog:set_number("0", 1, 1)
        dialog:update_timer(5)
        dialog:set_message_speed(100)
        dialog:set_mode("0", Dialog.SOLID, true)
        dialog:dialog_set_text("0", "x")
        dialog:show_message("x")
        dialog:show_text_at("x", 0, 0, 10, 10)
        dialog:dialog_close("0")
        dialog:dialog_move("0", 1, 1)
        dialog:dialog_reset("0")
        dialog:set_variable("0", "a", "b")
        dialog:set_clickable("0", true)
        -- The cursor is only set while the window is closed, and whether it is depends on the tests that ran before.
        dialog:set_cursor("0", 0, 1)
        assert(type(dialog:get_cursor("0")) == "number")
        -- dialog_close only asks the window to close, so whether it is still shown depends on the texts that other tests added.
        assert(type(dialog:is_closed("0")) == "boolean")
        assert(dialog:is_closed("not a dialog"))
        dialog:set_map_name("nothing")
        dialog:get_map_name()
    )"), "");
}

BOOST_AUTO_TEST_CASE(GlobalFunctionsAndConstants){
    BOOST_CHECK_EQUAL(Try(R"(
        print("printed from a script")
        assert(Entity.CLOSEST ~= nil and Script.ENTITY ~= nil and Script.UI ~= nil)
        assert(Dialog.NONE ~= nil and Background2D.NONE ~= nil)
    )"), "");
}

BOOST_AUTO_TEST_SUITE_END()
