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
#include "installer/decompiler/field/FieldDecompiler.h"

BOOST_AUTO_TEST_CASE(TestFieldDecompiler){
    std::vector<unsigned char> script(104, 0);
    script[0] = 0x02;
    script[1] = 0x05;
    script[2] = 1;
    script[9] = 2;
    script[32] = 'D';
    script[33] = 'o';
    script[34] = 'o';
    script[35] = 'r';
    for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;

    for (unsigned char type = 0; type <= 2; ++type){
        const unsigned char instruction[] = {0xc3, 0, 0, type, 128, 0, 0, 0, 0, 0, 30, 0};
        script.insert(script.end(), std::begin(instruction), std::end(instruction));
    }
    script.push_back(0);
    script[4] = static_cast<unsigned char>(script.size());
    script[5] = static_cast<unsigned char>(script.size() >> 8);

    FieldScriptFormatter formatter;
    const std::string output = FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    BOOST_CHECK(output.find("offset_to_position(1, 0, 0, Entity.NONE, 1)") != std::string::npos);
    BOOST_CHECK(output.find("offset_to_position(1, 0, 0, Entity.LINEAR, 1)") != std::string::npos);
    BOOST_CHECK(output.find("offset_to_position(1, 0, 0, Entity.SMOOTH, 1)") != std::string::npos);
}

static std::string DecompileInstructions(const std::vector<unsigned char>& instructions){
    std::vector<unsigned char> script(104, 0);
    script[0] = 0x02;
    script[1] = 0x05;
    script[2] = 1;
    script[9] = 2;
    script[32] = 'D';
    script[33] = 'o';
    script[34] = 'o';
    script[35] = 'r';
    for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;
    script.insert(script.end(), instructions.begin(), instructions.end());
    script.push_back(0); // RET
    script[4] = static_cast<unsigned char>(script.size());
    script[5] = static_cast<unsigned char>(script.size() >> 8);
    FieldScriptFormatter formatter;
    return FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
}

namespace{
    class DefaultAnimationFormatter : public FieldScriptFormatter{
        public:
            std::string GetDefaultAnimationName(int char_id) override{
                return char_id == 2 ? "stand" : "";
            }
    };
}

static FieldDecompiler::DecompiledScript DecompileFully(
  const std::vector<unsigned char>& instructions, FieldScriptFormatter& formatter
){
    std::vector<unsigned char> script(104, 0);
    script[0] = 0x02;
    script[1] = 0x05;
    script[2] = 1;
    script[9] = 2;
    script[32] = 'D';
    script[33] = 'o';
    script[34] = 'o';
    script[35] = 'r';
    for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;
    script.insert(script.end(), instructions.begin(), instructions.end());
    script.push_back(0); // RET
    script[4] = static_cast<unsigned char>(script.size());
    script[5] = static_cast<unsigned char>(script.size() >> 8);
    return FieldDecompiler::Decompile("synthetic", script, formatter);
}

static std::string DecompileWith(
  const std::vector<unsigned char>& instructions, FieldScriptFormatter& formatter
){return DecompileFully(instructions, formatter).luaScript;}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerModelWithoutIdleGetsDefaultAnimation){
    DefaultAnimationFormatter formatter;
    // CHAR 2: the formatter has an animation for it.
    const std::string with_animation = DecompileWith({0xA1, 2}, formatter);
    BOOST_CHECK(
      with_animation.find("self.Door:set_stand_animation(\"stand\") -- No Idle animation")
      != std::string::npos
    );
    BOOST_CHECK(with_animation.find("self.Door:play_animation(\"stand\")") != std::string::npos);
    // CHAR 1: the formatter has none, as when the model already has an Idle animation.
    const std::string without_animation = DecompileWith({0xA1, 1}, formatter);
    BOOST_CHECK(without_animation.find("self.Door = entity_manager") != std::string::npos);
    BOOST_CHECK(without_animation.find("set_stand_animation") == std::string::npos);
    // The default formatter never adds one.
    FieldScriptFormatter plain_formatter;
    BOOST_CHECK(
      DecompileWith({0xA1, 2}, plain_formatter).find("set_stand_animation") == std::string::npos
    );
}

namespace{
    class NamedAnimationFormatter : public FieldScriptFormatter{
        public:
            std::string GetFriendlyAnimationName(int char_id, int id) override{
                return "anim" + std::to_string(id);
            }
    };
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerNonWaitingAnimationsDontWait){
    NamedAnimationFormatter formatter;
    // ANIM!1 3, 1 - ANIME2 2, 1 - CANIM1 4, 0, 14, 1 - CANM!1 5, 15, 29, 1.
    const std::string output = DecompileWith(
      {0xAF, 3, 1, 0xAE, 2, 1, 0xB0, 4, 0, 14, 1, 0xB1, 5, 15, 29, 1}, formatter
    );
    BOOST_CHECK(output.find("self.Door:play_animation_stop(\"anim3\") -- speed 1") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:play_animation(\"anim2\") -- speed 1") != std::string::npos);
    BOOST_CHECK(
      output.find("self.Door:play_animation(\"anim4\", 0, 0.466667) -- speed 1") != std::string::npos
    );
    BOOST_CHECK(
      output.find("self.Door:play_animation_stop(\"anim5\", 0.5, 0.966667) -- speed 1")
      != std::string::npos
    );
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
    // None of them waits.
    BOOST_CHECK(output.find("animation_sync") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerEventsOfALineDoNotRunWhileItIsOff){
    // An entity whose script 5 (on_near_once) is its own code, and the other scripts share another.
    std::vector<unsigned char> script(104, 0);
    script[0] = 0x02;
    script[1] = 0x05;
    script[2] = 1;
    script[9] = 2;
    script[32] = 'D';
    script[33] = 'o';
    script[34] = 'o';
    script[35] = 'r';
    for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;
    // The code of each script comes after the previous one. The first one has a LINE, which makes
    // the entity a line, and its scripts the events of one.
    script[40 + 5 * 2] = 118;
    for (size_t index = 6; index < 32; ++index) script[40 + index * 2] = 119;
    script.push_back(0xD0); // LINE, with six values of two bytes
    for (int i = 0; i < 12; ++i) script.push_back(0);
    script.push_back(0); // RET of the first scripts
    script.push_back(0); // RET of on_near_once
    script.push_back(0); // RET of the last scripts
    script[4] = static_cast<unsigned char>(script.size());
    script[5] = static_cast<unsigned char>(script.size() >> 8);
    FieldScriptFormatter formatter;
    const std::string output = FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    const size_t function = output.find("on_near_once = function(self)");
    BOOST_REQUIRE(function != std::string::npos);
    const size_t guard = output.find("if self.on ~= nil and self.on == false then", function);
    const size_t body = output.find("--[[", function);
    BOOST_CHECK(guard != std::string::npos && guard < body);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerMovaWalksToTheEntityAndWaits){
    FieldScriptFormatter formatter;
    // MOVA 0: the only entity of the synthetic field.
    const std::string output = DecompileWith({0xAA, 0}, formatter);
    const size_t walk = output.find("self.Door:move_to_entity(entity_manager:get_entity(\"Door\"))");
    const size_t wait = output.find("self.Door:move_sync()");
    BOOST_REQUIRE(walk != std::string::npos && wait != std::string::npos);
    BOOST_CHECK(walk < wait);
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerMoviesAreChosenPlayedAndTheirFrameRead){
    FieldScriptFormatter formatter;
    // PMVIE 53, MOVIE, MVIEF into the variable 6 of the bank 6.
    const std::string output = DecompileWith({0xF8, 53, 0xF9, 0xFA, 0x06, 0x06}, formatter);
    const size_t set = output.find("movie_player:set(\"opening\", ");
    const size_t play = output.find("movie_player:play()");
    const size_t frame = output.find("Banks[6][6] = movie_player:get_frame()");
    BOOST_REQUIRE(set != std::string::npos && play != std::string::npos);
    BOOST_REQUIRE(frame != std::string::npos);
    BOOST_CHECK(set < play && play < frame);
    // An unknown movie is not played.
    BOOST_CHECK(DecompileWith({0xF8, 200}, formatter).find("movie_player:set") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerScreenFades){
    FieldScriptFormatter formatter;
    // FADE 255, 0, 0, speed 8, type 5 - NFADE type 11, 10, 20, 30, 15 frames - FADEW.
    const std::string output = DecompileWith(
      {0x6B, 0, 0, 255, 0, 0, 8, 5, 0, 0x25, 0, 0, 11, 10, 20, 30, 15, 0, 0x6C}, formatter
    );
    BOOST_CHECK(output.find("screen_fade:fade(5, 255, 0, 0, 8)") != std::string::npos);
    BOOST_CHECK(output.find("screen_fade:nfade(11, 10, 20, 30, 15)") != std::string::npos);
    BOOST_CHECK(output.find("screen_fade:wait()") != std::string::npos);
    // They used to be comments.
    BOOST_CHECK(output.find("-- fade:") == std::string::npos);
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerWindowCloseTalkRangeAndFacing){
    FieldScriptFormatter formatter;
    // WCLS 2 - TALKR 64 - TLKR2 128 - DIRA 0.
    const std::string output = DecompileWith(
      {0x2E, 2, 0xC5, 0, 64, 0xD6, 0, 128, 0, 0xB6, 0}, formatter
    );
    BOOST_CHECK(output.find("dialog:dialog_close(\"2\")") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_talk_radius(0.5)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_talk_radius(1)") != std::string::npos);
    BOOST_CHECK(
      output.find("self.Door:face_entity(entity_manager:get_entity(\"Door\"))") != std::string::npos
    );
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerAspedSetsTheAnimationSpeed){
    FieldScriptFormatter formatter;
    // ASPED 16 (normal speed), ASPED 32 (double) and ASPED 8 (half).
    const std::string output = DecompileWith(
      {0xBD, 0, 16, 0, 0xBD, 0, 32, 0, 0xBD, 0, 8, 0}, formatter
    );
    BOOST_CHECK(output.find("self.Door:set_animation_speed(1)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_animation_speed(2)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_animation_speed(0.5)") != std::string::npos);
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerShakeKeepsItsParameters){
    FieldScriptFormatter formatter;
    // SHAKE 0, 0, 2, 0, 0, 5, 2 (shake the Y axis) and SHAKE 0, 0, 0, 0, 1, 0, 1 (stop).
    const std::string output = DecompileWith(
      {0x5E, 0, 0, 2, 0, 0, 5, 2, 0x5E, 0, 0, 0, 0, 1, 0, 1}, formatter
    );
    BOOST_CHECK(output.find("background2d:shake(2, 0, 0, 5, 2)") != std::string::npos);
    BOOST_CHECK(output.find("background2d:shake(0, 0, 1, 0, 1)") != std::string::npos);
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerAnimwWaitsForTheAnimation){
    NamedAnimationFormatter formatter;
    // ANIM!1 3, 1 and then ANIMW: the script waits after starting the animation.
    const std::string output = DecompileWith({0xAF, 3, 1, 0xAC}, formatter);
    const size_t start = output.find("self.Door:play_animation_stop(\"anim3\")");
    const size_t wait = output.find("self.Door:animation_sync()");
    BOOST_REQUIRE(start != std::string::npos && wait != std::string::npos);
    BOOST_CHECK(start < wait);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerBackgroundAreas){
    FieldScriptFormatter formatter;
    // BGON 0, 0, 2, 0 - BGOFF 0, 0, 8, 2 - BGCLR 0, 8.
    const std::string output = DecompileWith(
      {0xE0, 0, 2, 0, 0xE1, 0, 8, 2, 0xE4, 0, 8}, formatter
    );
    BOOST_CHECK(output.find("background2d:area_on(2, 0)") != std::string::npos);
    BOOST_CHECK(output.find("background2d:area_off(8, 2)") != std::string::npos);
    BOOST_CHECK(output.find("background2d:area_clear(8)") != std::string::npos);
    // They used to be comments.
    BOOST_CHECK(output.find("-- field:background_") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerReportsTheBackgroundAreasItControls){
    FieldScriptFormatter formatter;
    const auto literal = DecompileFully({0xE0, 0, 2, 0, 0xE1, 0, 8, 2, 0xE4, 0, 5}, formatter);
    BOOST_CHECK(literal.background_areas == std::set<int>({2, 5, 8}));
    BOOST_CHECK(!literal.background_areas_dynamic);
    // BGON with the area read from bank 1, address 3: any area could be controlled.
    const auto from_variable = DecompileFully({0xE0, 0x10, 3, 0}, formatter);
    BOOST_CHECK(from_variable.background_areas_dynamic);
    // A script that doesn't touch the background controls no area.
    const auto none = DecompileFully({}, formatter);
    BOOST_CHECK(none.background_areas.empty());
    BOOST_CHECK(!none.background_areas_dynamic);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerFmoveWaitsAndKeepsTheAnimation){
    FieldScriptFormatter formatter;
    // FMOVE 0, 0, 128, -256: both bank nibbles zero, then X and Y as signed shorts.
    const std::string output = DecompileWith({0xAD, 0, 0x80, 0x00, 0x00, 0xFF}, formatter);
    BOOST_CHECK(output.find("UNIMPLMENTED INSTRUCTION: \"FMOVE\"") == std::string::npos);
    const size_t off = output.find("self.Door:move_auto_animation(false)");
    const size_t move = output.find("self.Door:move_to_position(");
    const size_t sync = output.find("self.Door:move_sync()");
    const size_t on = output.find("self.Door:move_auto_animation(true)");
    BOOST_REQUIRE(off != std::string::npos && move != std::string::npos);
    BOOST_REQUIRE(sync != std::string::npos && on != std::string::npos);
    // The move must end before the automatic animation comes back.
    BOOST_CHECK(off < move);
    BOOST_CHECK(move < sync);
    BOOST_CHECK(sync < on);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerBattleKeepsItsId){
    FieldScriptFormatter formatter;
    // BATTLE 0, 0, 328 and BATTLE 0, 0, 7.
    const std::string output = DecompileWith({0x70, 0, 0x48, 0x01, 0x70, 0, 0x07, 0x00}, formatter);
    BOOST_CHECK(output.find("Battle.start(328)") != std::string::npos);
    BOOST_CHECK(output.find("Battle.start(7)") != std::string::npos);
    BOOST_CHECK(output.find("Battle.start(0)") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerMessageInUndefinedWindow){
    // MESSAGE 0, 0 and MESSAGE 1, 0, where no WINDOW defines any of them.
    const std::string output = DecompileInstructions({0x40, 0, 0, 0x40, 1, 0});
    BOOST_CHECK(
      output.find("dialog:dialog_open(\"0\", 16, 176, 288, 56) -- Default, no WINDOW")
      != std::string::npos
    );
    BOOST_CHECK(
      output.find("dialog:dialog_open(\"1\", 16, 176, 288, 56) -- Default, no WINDOW")
      != std::string::npos
    );
    // The window must be opened before the text is set.
    BOOST_CHECK(
      output.find("dialog_open(\"0\"") < output.find("dialog:dialog_set_text(\"0\", \"synthetic_0\")")
    );
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerMessageInDefinedWindow){
    // WINDOW 1, 83, 120, 138, 25 and then MESSAGE 1, 0. Window 0 is not defined.
    const std::string output = DecompileInstructions(
      {0x50, 1, 83, 0, 120, 0, 138, 0, 25, 0, 0x40, 1, 0, 0x40, 0, 0}
    );
    BOOST_CHECK(output.find("dialog:dialog_open(\"1\", 83, 120, 138, 25)") != std::string::npos);
    BOOST_CHECK(output.find("dialog_open(\"1\", 16, 176") == std::string::npos);
    BOOST_CHECK(output.find("dialog_open(\"0\", 16, 176, 288, 56)") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerOnUpdateRunsOnce){
    std::vector<unsigned char> script(104, 0);
    script[0] = 0x02;
    script[1] = 0x05;
    script[2] = 1;
    script[9] = 2;
    script[32] = 'D';
    script[33] = 'o';
    script[34] = 'o';
    script[35] = 'r';
    for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;
    // The first RET ends the init script (on_start), the code after it is the main script
    // (on_update).
    script.push_back(0); // RET
    script.push_back(0); // RET
    script[4] = static_cast<unsigned char>(script.size());
    script[5] = static_cast<unsigned char>(script.size() >> 8);

    FieldScriptFormatter formatter;
    const std::string output = FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    const size_t on_update = output.find("on_update = function(self)");
    BOOST_REQUIRE(on_update != std::string::npos);
    const std::string body = output.substr(on_update);
    // The engine runs on_update again once it ends, but a script that returns is over.
    const size_t guard = body.find("if self.on_update_finished then");
    const size_t mark = body.find("self.on_update_finished = true");
    BOOST_CHECK(guard != std::string::npos);
    BOOST_CHECK(mark != std::string::npos);
    BOOST_CHECK(guard < mark);
    // Other functions must keep running normally.
    BOOST_CHECK(output.substr(0, on_update).find("on_update_finished") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerScrollInstructions){
    std::vector<unsigned char> script(104, 0);
    script[0] = 0x02;
    script[1] = 0x05;
    script[2] = 1;
    script[9] = 2;
    script[32] = 'D';
    script[33] = 'o';
    script[34] = 'o';
    script[35] = 'r';
    for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;

    const unsigned char instructions[] = {
      0x63, 0, 128, 0, 0, 3, // SCRLA: Smooth scroll to entity 0, in 128 frames.
      0x63, 0, 0, 0, 0, 1, // SCRLA: Instant scroll to entity 0.
      0x67, // SCRLW
      0x62, 0, 30, 0, 2, // SCRLC: Linear scroll to the player, in 30 frames.
      0x62, 0, 0, 0, 1, // SCRLC: This type has no effect.
      0x65 // SCRCC
    };
    script.insert(script.end(), std::begin(instructions), std::end(instructions));
    script.push_back(0);
    script[4] = static_cast<unsigned char>(script.size());
    script[5] = static_cast<unsigned char>(script.size() >> 8);

    FieldScriptFormatter formatter;
    const std::string output = FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    const std::string get_door = "entity_manager:get_entity(\"Door\")";
    BOOST_CHECK(
      output.find("scroll_to_entity(" + get_door + ", Background2D.SMOOTH, 4.266667)")
      != std::string::npos
    );
    BOOST_CHECK(
      output.find("scroll_to_entity(" + get_door + ", Background2D.NONE, 0.000000)")
      != std::string::npos
    );
    BOOST_CHECK(output.find("background2d:scroll_sync()") != std::string::npos);
    BOOST_CHECK(
      output.find("scroll_to_player(Background2D.LINEAR, 1.000000)") != std::string::npos
    );
    BOOST_CHECK(output.find("-- SCRLC without effect") != std::string::npos);
    BOOST_CHECK(output.find("scroll_to_player(Background2D.NONE, 0)") != std::string::npos);
}


BOOST_AUTO_TEST_CASE(TestFieldDecompilerSpecialOpcodes){
    // The opcodes after SPECIAL (0x0F) have different lengths: a wrong one would break the rest.
    const std::string output = DecompileInstructions({
      0x0f, 0xf5, 1,       // ARROW
      0x0f, 0xf7, 0x01, 9, // GMSPD to bank 1, address 9
      0x0f, 0xf8, 0, 255,  // SMSPD
      0x0f, 0xf9,          // FLMAT
      0x0f, 0xfa,          // FLITM
      0x0f, 0xfb, 1,       // BTLCK
      0x0f, 0xfc, 0,       // MVLCK
      0x0f, 0xfd, 4, 10,   // SPCNM
      0x0f, 0xfe,          // RSGLB
      0x0f, 0xff           // CLITM
    });
    BOOST_CHECK(output.find("entity_manager:set_field_pointer(false)") != std::string::npos);
    BOOST_CHECK(output.find("= get_field_message_speed()") != std::string::npos);
    BOOST_CHECK(output.find("set_field_message_speed(255)") != std::string::npos);
    BOOST_CHECK(output.find("fill_materia()") != std::string::npos);
    BOOST_CHECK(output.find("fill_items()") != std::string::npos);
    BOOST_CHECK(output.find("Battle.set_lock(true)") != std::string::npos);
    BOOST_CHECK(output.find("movie_player:set_lock(false)") != std::string::npos);
    BOOST_CHECK(output.find("set_character_name(4, \"synthetic_10\")") != std::string::npos);
    BOOST_CHECK(output.find("reset_game_variables()") != std::string::npos);
    BOOST_CHECK(output.find("clear_items()") != std::string::npos);
    BOOST_CHECK(output.find("not implemented") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerBattleModeResultAndTable){
    const std::string output = DecompileInstructions({
      0x22, 0x28, 0x01, 0x01, 0x00, // BTMD2 with all of its flags
      0x23, 0x06, 8,                // BTRLD to bank 6, address 8
      0x4b, 0,                      // BTLTB
      0x4b, 1
    });
    // 0x28, no victory pose (0x200) and no game over (0x100).
    BOOST_CHECK(output.find("battle_manager:set_mode(808)") != std::string::npos);
    BOOST_CHECK(output.find("= Battle.result") != std::string::npos);
    BOOST_CHECK(output.find("entity_manager:set_encounter_table(1)") != std::string::npos);
    BOOST_CHECK(output.find("entity_manager:set_encounter_table(2)") != std::string::npos);
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerGameLogicOpcodes){
    const std::string output = DecompileInstructions({
      0x9c, 0x65, 0x01, 10, 20, 30,          // 2BYTE
      0xd4, 0x60, 0x06, 43, 0, 0xf5, 1, 5, 0, 39, // SIN
      0xd5, 0x60, 0x06, 43, 0, 168, 0, 5, 0, 35,  // COS
      0x4d, 0x00, 2, 1, 0,                   // HPU
      0x4f, 0x00, 1, 0xe8, 3,                // HPD
      0x45, 0x00, 0, 10, 0,                  // MPU
      0x47, 0x00, 0, 10, 0,                  // MPD
      0x3f,                                  // HMPMAX3
      0xb7, 0x05, 3, 7,                      // GETDIR
      0x73, 0x05, 1, 8,                      // PGTDR
      0x74, 0x05, 2, 9,                      // GETPC
      0x75, 0x66, 0x66, 0, 1, 3, 5, 7,       // PXYZI
      0xff                                   // GAMEOVER
    });
    for (const char* line : {
      ") % 256 + (", "= field_sin(", ", 501, 5)", "= field_cos(", "change_party_hp(2, (1))",
      "change_party_hp(1, -(1000))", "change_party_mp(0, (10))", "change_party_mp(0, -(10))",
      "restore_party()", "getdir(5, 7, 3)", "pgtdr(5, 8, 1)", "= get_party_character(2)",
      "pxyzi(6, 6, 6, 6, 0, 1, 3, 5, 7, ", "game_over()"
    }){
        BOOST_CHECK_MESSAGE(output.find(line) != std::string::npos, line);
    }
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerMovementOpcodes){
    const std::string output = DecompileInstructions({
      0x2a, 1,                      // PMOVA
      0x34, 2,                      // PDIRA
      0x35, 0, 15, 2,               // PTURA
      0xb5, 0x00, 0x10, 0xfe, 30, 1, // TURN, -496
      0xde,                         // TURNW
      0xdd,                         // ANIMB
      0xdc, 1, 1, 2,                // CCANM
      0xdb, 1                       // FCFIX
    });
    for (const char* line : {
      "move_to_party_member(self.Door, 1)", "face_party_member(self.Door, 2)",
      "turn_to_party_member(self.Door, 0, Entity.CLOSEST, 0.5)",
      ":turn_to_direction(-697.5, Entity.DIRECT, Entity.LINEAR, 1)", ":turn_sync()",
      ":stop_animation()", "set_player_move_animation(\"run\", ", ":set_direction_fixed(true)"
    }){
        BOOST_CHECK_MESSAGE(output.find(line) != std::string::npos, line);
    }
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerWindowBackgroundAndMusicOpcodes){
    const std::string output = DecompileInstructions({
      0x51, 1, 70, 0, 0xff, 0xff,              // WMOVE
      0x53, 2,                                 // WREST
      0x57, 0x05, 0x55, 3, 7, 8, 9,            // SWCOL
      0xe2, 0x00, 1,                           // BGROL
      0xe3, 0x00, 1,                           // BGROL2
      0xe8, 0x00, 0x05, 32, 48, 10, 160,       // RTPAL
      0xed, 0x05, 0x00, 6, 22, 0, 25, 0,       // CPPAL2
      0xef, 0x05, 0x55, 0x00, 0, 16, 1, 2, 3, 4, 254, // ADPAL2
      0x6f, 0x00, 40, 0, 0, 3,                 // SCRLP
      0xf5, 1,                                 // MULCK
      0xfc, 3,                                 // FMUSC
      0x0e, 1                                  // DSKCG
    });
    for (const char* line : {
      "dialog:dialog_move(\"1\", 70, -1)", "dialog:dialog_reset(\"2\")", "set_window_colour(3, ",
      "background2d:area_roll(1, 1)", "background2d:area_roll(1, -1)",
      "background2d:palette_rotate(32, 48, ", ", (160) + 1)",
      "background2d:palette_copy_colors(6, 0, 22, ", ", (0) + 1)",
      "background2d:palette_add_colors(0, 16, 1, (254) + 1, ",
      "scroll_to_party_member(0, Background2D.SMOOTH, ", "music_lock(true)", "set_resume_music(3)"
    }){
        BOOST_CHECK_MESSAGE(output.find(line) != std::string::npos, line);
    }
    BOOST_CHECK(output.find("UNIMPLMENTED") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerRettoReplacesTheMainLoop){
    const std::string output = DecompileInstructions({
      0x07, 0xe0 // RETTO to the script 0, priority 7
    });
    const size_t stop = output.find("self.on_update_finished = true");
    const size_t request = output.find("script:request(Script.ENTITY, \"Door\", ");
    BOOST_CHECK(request != std::string::npos);
    BOOST_CHECK(stop != std::string::npos && stop < request);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerSoundOperations){
    // AKAO: banks, operation, a byte and four words.
    const auto akao = [](std::vector<unsigned char>& code, unsigned char op, unsigned char first,
      int second, int third){
        const unsigned char bytes[] = {0xf2, 0, 0, 0, op, first,
          static_cast<unsigned char>(second), static_cast<unsigned char>(second >> 8),
          static_cast<unsigned char>(third), static_cast<unsigned char>(third >> 8), 0, 0, 0, 0};
        code.insert(code.end(), std::begin(bytes), std::end(bytes));
    };
    std::vector<unsigned char> code = {0xf1, 0x00, 53, 0, 70}; // SOUND
    akao(code, 0x29, 30, 54, 0);
    akao(code, 0xa2, 127, 0, 0);
    akao(code, 0xa5, 60, 32, 0);
    akao(code, 0xb0, 0xd0, 0, 0);
    akao(code, 0xc1, 30, 127, 0);
    akao(code, 0xc2, 60, 0, 127);
    akao(code, 0xc8, 0, 0, 0);
    akao(code, 0xf1, 0, 0, 0);
    const std::string output = DecompileInstructions(code);
    for (const char* line : {
      "field_sounds(70, 53)", "field_sound(2, 30, 54)",
      "audio_manager:set_channel_volume(3, 127, 0)",
      "audio_manager:set_channel_volume(2, 32, (60) / 60)",
      "audio_manager:set_channel_pitch(1, signed_byte(208), 0)",
      "audio_manager:set_track_volume(127, (30) / 60)",
      "audio_manager:set_track_volume(0, 0)", "audio_manager:set_track_volume(127, (60) / 60)",
      "-- AKAO 0xc8 does nothing in the PC version.", "audio_manager:stop_sounds()"
    }){
        BOOST_CHECK_MESSAGE(output.find(line) != std::string::npos, line);
    }
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerTransparentModel){
    // KAWAI: the opcode, the length of the instruction, the operation and its operands.
    const std::string output = DecompileInstructions({0x28, 4, 0x01, 1, 0x28, 4, 0x01, 0});
    BOOST_CHECK(output.find("self.Door:set_transparent(true)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_transparent(false)") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerModelTint){
    // -150 red, 100 green and no blue.
    const std::string output = DecompileInstructions(
      {0x28, 10, 0x02, 0x6a, 0xff, 100, 0, 0, 0, 1}
    );
    BOOST_CHECK(output.find("self.Door:set_colour_offset(-150, 100, 0)") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerEyes){
    const std::string output = DecompileInstructions({
      0x28, 7, 0x00, 2, 2, 0, 0, // KAWAI EYETX
      0x26, 1,                   // BLINK
      0x26, 0
    });
    BOOST_CHECK(output.find("self.Door:set_eyes(2, 2, 0)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_blinking(false)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_blinking(true)") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerModelColourFade){
    const std::string output = DecompileInstructions({
      0x28, 24, 0x06, 0, 0, 99, 0, 47, 0, 0x8b, 0xff, 0, 0, 0, 0, 0, 0, 1, 0, 2, 0, 3, 0, 1,
      0x28, 4, 0x06, 1, // Start
      0x29              // KAWIW
    });
    for (const char* line : {
      "self.Door:set_colour_fade(99, 47, -117, 0, 0, 0, 1, 2, 3)",
      "self.Door:start_colour_fade()", "self.Door:kawai_sync()"
    }){
        BOOST_CHECK_MESSAGE(output.find(line) != std::string::npos, line);
    }
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerGlint){
    const std::string output = DecompileInstructions({
      0x28, 5, 0x0d, 0, 0, // SHINE 0, 0
      0x28, 4, 0x0d, 1,
      0x28, 5, 0x0d, 2, 0
    });
    BOOST_CHECK(output.find("self.Door:set_shine(true)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_shine(false)") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerModelParts){
    const std::string output = DecompileInstructions({
      0x28, 8, 0x0a, 2, 6, 1, 5, 0, // SBOBJ: show 6, hide 5
      0x28, 3, 0xff                 // RESET
    });
    BOOST_CHECK(output.find("self.Door:set_part_visible(6, true)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:set_part_visible(5, false)") != std::string::npos);
    BOOST_CHECK(output.find("self.Door:show_all_parts()") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestFieldDecompilerBackgroundMovieAndFieldDisplay){
    const std::string output = DecompileInstructions({
      0x27, 1,  // BGMOVIE
      0x27, 0,
      0x69, 1,  // MPDSP
      0x69, 0
    });
    BOOST_CHECK(output.find("entity_manager:set_background_movie(true)") != std::string::npos);
    BOOST_CHECK(output.find("entity_manager:set_background_movie(false)") != std::string::npos);
    BOOST_CHECK(output.find("entity_manager:set_field_display(false)") != std::string::npos);
    BOOST_CHECK(output.find("entity_manager:set_field_display(true)") != std::string::npos);
}
