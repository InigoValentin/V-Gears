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
#include <string>
#include "installer/decompiler/field/FieldDecompiler.h"
#include "installer/decompiler/field/FieldCodeGenerator.h"
#include "installer/decompiler/field/FieldDisassembler.h"

namespace{

    typedef std::vector<unsigned char> Code;

    std::string Decompile(const Code& instructions){
        std::vector<unsigned char> script(104, 0);
        script[0] = 0x02;
        script[1] = 0x05;
        script[2] = 1;
        script[9] = 2;
        script[32] = 'D'; script[33] = 'o'; script[34] = 'o'; script[35] = 'r';
        for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;
        script.insert(script.end(), instructions.begin(), instructions.end());
        script.push_back(0);   // RET
        script[4] = static_cast<unsigned char>(script.size());
        script[5] = static_cast<unsigned char>(script.size() >> 8);
        FieldScriptFormatter formatter;
        return FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    }

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    // IFUB: opcode, banks, 1 byte source, 1 byte destination, type, jump. A jump of 3 goes to just after the
    // NOP and RET that are the body, so the condition is the only thing that matters.
    std::string Ifub(unsigned char type, unsigned char banks = 0x00, unsigned char source = 0x10, unsigned char dest = 0x05){
        return Decompile({0x14, banks, source, dest, type, 0x03, 0x5F, 0x00});
    }

    // IFSW: the same, with 16 bit source and destination.
    std::string Ifsw(unsigned char type, unsigned source, unsigned dest){
        return Decompile({
            0x16, 0x00, static_cast<unsigned char>(source & 0xFF), static_cast<unsigned char>(source >> 8),
            static_cast<unsigned char>(dest & 0xFF), static_cast<unsigned char>(dest >> 8), type, 0x03, 0x5F, 0x00
        });
    }

    // IFKEY, IFKEYON and IFKEYOFF: opcode, 16 bit key mask, jump.
    std::string Key(unsigned char opcode, unsigned keys){
        return Decompile({opcode, static_cast<unsigned char>(keys & 0xFF), static_cast<unsigned char>(keys >> 8), 0x03, 0x5F, 0x00});
    }

}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpComparisons){
    const char* operators[] = {"==", "~=", ">", "<", ">=", "<="};
    for (unsigned char type = 0; type < 6; ++ type){
        BOOST_CHECK_MESSAGE(Has(Ifub(type), std::string("if (16 ") + operators[type] + " 5) then"), "type " << int(type));
    }
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpBitOperationsAreFunctionsThatCompareWithZero){
    // LuaJIT has no operators for bits, and a number is always true in Lua.
    BOOST_CHECK(Has(Ifub(6), "bit_and(16, 5) ~= 0"));
    BOOST_CHECK(Has(Ifub(7), "bit_xor(16, 5) ~= 0"));
    BOOST_CHECK(Has(Ifub(8), "bit_or(16, 5) ~= 0"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpBitTests){
    BOOST_CHECK(Has(Ifub(9), "get_bank_bit(0, 16, 5) == 1"));
    BOOST_CHECK(Has(Ifub(0xA), "get_bank_bit(0, 16, 5) == 0"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpUnknownOperatorIsAnError){
    // The exception tells the address and the operator, so the field can be found.
    try{
        Ifub(0xB);
        BOOST_ERROR("an unknown operator was accepted");
    }
    catch (const UnknownConditionalOperatorException& e){
        BOOST_CHECK(std::string(e.what()).find("11") != std::string::npos);
    }
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpVariablesComeFromTheBanks){
    // With a bank, the values are addresses of variables, not constants.
    const std::string with_bank = Ifub(0, 0x11);
    BOOST_CHECK(!Has(with_bank, "if (16 == 5)"));
    BOOST_CHECK(Has(with_bank, "if ("));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpSignedWordsAreNegative){
    // The values of IFSW are signed 16 bit: 65504 is -32.
    BOOST_CHECK(Has(Ifsw(2, 65504, 3), "if (-32 > 3) then"));
    BOOST_CHECK(Has(Ifsw(3, 5, 0xFFFF), "if (5 < -1) then"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpKeys){
    BOOST_CHECK(Has(Key(0x30, 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x31, 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x32, 16), "entity_manager:is_key_off(16)"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpInvalidKeysAreRemoved){
    // The keys 512 and 1024 are invalid: they are cleared when set, and only then (so that 32768 stays).
    BOOST_CHECK(Has(Key(0x31, 512 | 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x31, 1024 | 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x31, 1024 | 512 | 1), "entity_manager:is_key_on(1)"));
    BOOST_CHECK(Has(Key(0x31, 32768), "entity_manager:is_key_on(32768)"));
    BOOST_CHECK(Has(Key(0x31, 32768 | 1024), "entity_manager:is_key_on(32768)"));
}

namespace{

    // The lines of the generated code of an instruction, with the spaces squeezed.
    std::string Body(const Code& code){
        const std::string out = Decompile(code);
        const size_t start = out.find("]]");
        std::string body = out.substr(start + 2, out.find("do return", start) - start - 2);
        std::string result;
        for (char c : body){
            if (c == '\n' || c == ' ') {if (!result.empty() && result.back() != ' ') result += ' ';}
            else result += c;
        }
        while (!result.empty() && result.back() == ' ') result.pop_back();
        return result;
    }

    // Variable 32 of bank 1 as the destination, and the constant 5 as the source.
    const unsigned char BANKS = 0x10;
    const unsigned char VAR = 0x20;

}

BOOST_AUTO_TEST_CASE(TestFieldMathAssignments){
    BOOST_CHECK_EQUAL(Body({0x80, BANKS, VAR, 0x05}), "Banks[1][32] = 5");
    BOOST_CHECK_EQUAL(Body({0x81, BANKS, VAR, 0x05, 0x01}), "Banks[1][32] = 261");
}

BOOST_AUTO_TEST_CASE(TestFieldMathByteOperationsWrapAt256){
    BOOST_CHECK_EQUAL(Body({0x85, BANKS, VAR, 0x05}), "Banks[1][32] = (Banks[1][32] + 5) % 256");
    BOOST_CHECK_EQUAL(Body({0x87, BANKS, VAR, 0x05}), "Banks[1][32] = (Banks[1][32] - 5) % 256");
    BOOST_CHECK_EQUAL(Body({0x89, BANKS, VAR, 0x05}), "Banks[1][32] = (Banks[1][32] * 5) % 256");
}

BOOST_AUTO_TEST_CASE(TestFieldMathDivisionAndModulo){
    BOOST_CHECK_EQUAL(Body({0x8B, BANKS, VAR, 0x05}), "Banks[1][32] = math_div(Banks[1][32], 5)");
    BOOST_CHECK_EQUAL(Body({0x8D, BANKS, VAR, 0x05}), "Banks[1][32] = Banks[1][32] % 5");
}

BOOST_AUTO_TEST_CASE(TestFieldMathBitOperationsUseFunctions){
    BOOST_CHECK_EQUAL(Body({0x8F, BANKS, VAR, 0x05}), "Banks[1][32] = bit_and(Banks[1][32], 5)");
    BOOST_CHECK_EQUAL(Body({0x91, BANKS, VAR, 0x05}), "Banks[1][32] = bit_or(Banks[1][32], 5)");
    BOOST_CHECK_EQUAL(Body({0x93, BANKS, VAR, 0x05}), "Banks[1][32] = bit_xor(Banks[1][32], 5)");
    BOOST_CHECK_EQUAL(Body({0x94, BANKS, VAR, 0x05, 0x01}), "Banks[1][32] = bit_xor(Banks[1][32], 261)");
    BOOST_CHECK_EQUAL(Body({0x82, BANKS, VAR, 0x05}), "set_bank_bit(1, 32, 5, 1)");
    BOOST_CHECK_EQUAL(Body({0x83, BANKS, VAR, 0x05}), "set_bank_bit(1, 32, 5, 0)");
}

BOOST_AUTO_TEST_CASE(TestFieldMathSaturatedByteOperationsStopAtTheLimits){
    BOOST_CHECK_EQUAL(
      Body({0x76, BANKS, VAR, 0x05}), "Banks[1][32] = Banks[1][32] + 5 if (Banks[1][32] > 255) then Banks[1][32] = 255 end"
    );
    BOOST_CHECK_EQUAL(
      Body({0x78, BANKS, VAR, 0x05}), "Banks[1][32] = Banks[1][32] - 5 if (Banks[1][32] < 0) then Banks[1][32] = 0 end"
    );
    BOOST_CHECK_EQUAL(
      Body({0x7A, 0x01, VAR}), "Banks[1][32] = Banks[1][32] + 1 if (Banks[1][32] > 255) then Banks[1][32] = 255 end"
    );
    BOOST_CHECK_EQUAL(
      Body({0x7C, 0x01, VAR}), "Banks[1][32] = Banks[1][32] - 1 if (Banks[1][32] < 0) then Banks[1][32] = 0 end"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldMathIncrementAndDecrement){
    BOOST_CHECK_EQUAL(Body({0x95, 0x01, VAR}), "Banks[1][32] = (Banks[1][32] + 1) % 256");
    BOOST_CHECK_EQUAL(Body({0x95, 0x02, VAR}), "Banks[2][32] = (Banks[2][32] + 1) % 256");
    BOOST_CHECK_EQUAL(Body({0x97, 0x01, VAR}), "Banks[1][32] = (Banks[1][32] - 1) % 256");
}

BOOST_AUTO_TEST_CASE(TestFieldMathWordOperations){
    BOOST_CHECK_EQUAL(Body({0x86, BANKS, VAR, 0x05, 0x01}), "Banks[1][32] = Banks[1][32] + 261");
    BOOST_CHECK_EQUAL(Body({0x8A, BANKS, VAR, 0x05, 0x01}), "Banks[1][32] = Banks[1][32] * 261");
    BOOST_CHECK_EQUAL(Body({0x79, BANKS, VAR, 0x05, 0x01}).substr(0, 37), "Banks[1][32] = Banks[1][32] - 261 if ");
}

BOOST_AUTO_TEST_CASE(TestFieldMathRandomIsAByte){
    BOOST_CHECK_EQUAL(Body({0x99, 0x01, VAR}), "Banks[1][32] = math.random(0, 255)");
}

namespace{

    // An instruction made from the format of its operands (as in the disassembler): N is a byte of two banks (0, so the
    // values are constants), B a byte and w or s a 16 bit value. The values are 1, 2, 3... in the order of the operands.
    Code Make(int opcode, const std::string& format){
        Code code = {static_cast<unsigned char>(opcode)};
        unsigned char value = 1;
        for (char f : format){
            if (f == 'N') code.push_back(0);
            else if (f == 'B') code.push_back(value ++);
            else{code.push_back(value ++); code.push_back(0);}
        }
        return code;
    }

    std::string Out(int opcode, const std::string& format){return Body(Make(opcode, format));}

}

BOOST_AUTO_TEST_CASE(TestFieldWindowInstructions){
    BOOST_CHECK_EQUAL(Out(OPCODES::WINDOW, "Bwwww"), "dialog:dialog_open(\"1\", 2, 3, 4, 5)");
    BOOST_CHECK_EQUAL(Out(OPCODES::WMOVE, "Bss"), "dialog:dialog_move(\"1\", 2, 3)");
    BOOST_CHECK_EQUAL(Out(OPCODES::WMODE, "BBB"), "dialog:set_mode(\"1\", 2, true)");
    BOOST_CHECK_EQUAL(Out(OPCODES::WREST, "B"), "dialog:dialog_reset(\"1\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::WCLSE, "B"), "dialog:dialog_close(\"1\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::SWCOL, "NNBBBB"), "set_window_colour(1, 2, 3, 4)");
    BOOST_CHECK_EQUAL(Out(OPCODES::MENU2, "B"), "menu_lock(true)");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowMessagesUseTheNameOfTheField){
    // MESSAGE opens the window with the default size if there was no WINDOW, shows the text of the dialog and waits.
    const std::string message = Out(OPCODES::MESSAGE, "BB");
    BOOST_CHECK(message.find("dialog:dialog_open(\"1\", 16, 176, 288, 56)") != std::string::npos);
    BOOST_CHECK(message.find("dialog:dialog_set_text(\"1\", \"synthetic_2\")") != std::string::npos);
    BOOST_CHECK(message.find("dialog:dialog_wait_for_close(\"1\")") != std::string::npos);
    BOOST_CHECK_EQUAL(Out(OPCODES::MPNAM, "B"), "set_map_name(\"synthetic_1\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::ASK, "NBBBBB"), "dialog_ask(\"1\", \"synthetic_2\", 3, 4, 0, 5)");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowVariables){
    BOOST_CHECK_EQUAL(Out(OPCODES::MPARA, "NBBB"), "dialog:set_variable(\"1\", \"var2\", tostring(3))");
    BOOST_CHECK_EQUAL(Out(OPCODES::MPRA2, "NBBw"), "dialog:set_variable(\"1\", \"var2\", tostring(3))");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowUnknownMenusAreCommented){
    BOOST_CHECK_EQUAL(Out(OPCODES::MENU, "NBB"), "-- Unknown menu 1 (2)");
}

BOOST_AUTO_TEST_CASE(TestFieldPartyInstructions){
    BOOST_CHECK_EQUAL(Out(OPCODES::PRTYP, "B"), "add_party_character(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::PRTYM, "B"), "remove_party_character(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::PRTYE, "BBB"), "set_field_party(1, 2, 3)");
    BOOST_CHECK_EQUAL(Out(OPCODES::SPTYE, "NNBBB"), "set_party_from_values(1, 2, 3)");
    BOOST_CHECK_EQUAL(Out(OPCODES::HMPMAX1, ""), "restore_party()");
    BOOST_CHECK_EQUAL(Out(OPCODES::MMBUD, "BB"), "set_character_enable(2, true)");
}

BOOST_AUTO_TEST_CASE(TestFieldPartyLockIsTheOppositeOfUnlock){
    BOOST_CHECK_EQUAL(Out(OPCODES::MMBLK, "B"), "set_party_lock(1, true)");
    BOOST_CHECK_EQUAL(Out(OPCODES::MMBUK, "B"), "set_party_lock(1, false)");
}

BOOST_AUTO_TEST_CASE(TestFieldPartyMoney){
    // The amount is 32 bits, from the 4 bytes after the banks.
    BOOST_CHECK_EQUAL(Out(OPCODES::GOLDU, "NBBBB"), "Inventory.add_money(67305985)");
    BOOST_CHECK_EQUAL(Out(OPCODES::GOLDD, "NBBBB"), "Inventory.remove_money(67305985)");
}

BOOST_AUTO_TEST_CASE(TestFieldCameraFades){
    BOOST_CHECK_EQUAL(Out(OPCODES::FADE, "NNBBBBBB"), "screen_fade:fade(5, 1, 2, 3, 4)");
    BOOST_CHECK_EQUAL(Out(OPCODES::NFADE, "NNBBBBBB"), "screen_fade:nfade(1, 2, 3, 4, 5)");
    BOOST_CHECK_EQUAL(Out(OPCODES::FADEW, ""), "screen_fade:wait()");
}

BOOST_AUTO_TEST_CASE(TestFieldCameraScrolls){
    // The positions of the scrolls of the background are multiplied by 3.
    BOOST_CHECK_EQUAL(
      Out(OPCODES::SCR2D, "Nss"), "background2d:scroll_to_position(1 * 3, 2 * 3, Background2D.NONE, 0)"
    );
    BOOST_CHECK_EQUAL(
      Out(OPCODES::SCR2DC, "NNssw"), "background2d:scroll_to_position(1 * 3, 2 * 3, Background2D.SMOOTH, 0.100000)"
    );
    BOOST_CHECK_EQUAL(
      Out(OPCODES::SCR2DL, "NNssw"), "background2d:scroll_to_position(1 * 3, 2 * 3, Background2D.LINEAR, 0.100000)"
    );
    BOOST_CHECK_EQUAL(Out(OPCODES::SCRCC, ""), "background2d:scroll_to_player(Background2D.NONE, 0)");
    BOOST_CHECK_EQUAL(Out(OPCODES::SCRLW, ""), "background2d:scroll_sync()");
    BOOST_CHECK_EQUAL(Out(OPCODES::VWOFT, "NssB"), "background2d:offset(2, 1) -- Speed 3");
}

BOOST_AUTO_TEST_CASE(TestFieldCameraScrollToAPartyMemberDependsOnTheType){
    // The last operand is the type: 1 none, 2 linear, 3 smooth, and anything else does nothing.
    BOOST_CHECK_EQUAL(
      Out(OPCODES::SCRLP, "NwBB"), "scroll_to_party_member(2, Background2D.SMOOTH, 0.033333)"
    );
    Code none = Make(OPCODES::SCRLP, "NwBB");
    none.back() = 9;
    BOOST_CHECK_EQUAL(Body(none), "-- SCRLP without effect");
}

BOOST_AUTO_TEST_CASE(TestFieldMediaInstructions){
    BOOST_CHECK_EQUAL(Out(OPCODES::MUSIC, "B"), "play_map_music(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::SOUND, "NwB"), "field_sounds(2, 1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::MVCAM, "B"), "movie_player:use_movie_camera(true)");
}

BOOST_AUTO_TEST_CASE(TestFieldMediaBackgroundMovieSpeedsUpThePlayer){
    // When the background is a movie the player walks 1.5 times faster (0x634904 of ff7.exe).
    BOOST_CHECK_EQUAL(Out(OPCODES::BGMOVIE, "B"), "entity_manager:set_background_movie(true)");
    Code off = Make(OPCODES::BGMOVIE, "B");
    off.back() = 0;
    BOOST_CHECK_EQUAL(Body(off), "entity_manager:set_background_movie(false)");
}

BOOST_AUTO_TEST_CASE(TestFieldMediaMusvtPlaysTheTrackAsCmuscWithOperation14){
    // ff7.exe 0x613a51: the track of the field with the AKAO operation 0x14.
    BOOST_CHECK_EQUAL(Out(OPCODES::MUSVT, "B"), "change_map_music(1, 0x14, 0)");
}

BOOST_AUTO_TEST_CASE(TestFieldUnimplementedInstructionsAreMarked){
    BOOST_CHECK_EQUAL(Out(OPCODES::WROW, "BB"), "-- UNIMPLMENTED INSTRUCTION: \"WROW\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::SCRLO, "B"), "-- UNIMPLMENTED INSTRUCTION: \"SCRLO\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::MUSVM, "B"), "-- UNIMPLMENTED INSTRUCTION: \"MUSVM\")");
}

BOOST_AUTO_TEST_CASE(TestFieldModuleBattleInstructions){
    BOOST_CHECK_EQUAL(Out(OPCODES::BATTLE, "Nw"), "Battle.start(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BTLMD, "w"), "battle_manager:set_mode(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BTLTB, "B"), "entity_manager:set_encounter_table(2)");
}

BOOST_AUTO_TEST_CASE(TestFieldModuleRandomEncountersFollowTheOperand){
    // A non-zero operand gives false, zero gives true.
    BOOST_CHECK_EQUAL(Out(OPCODES::BTLON, "B"), "entity_manager:random_encounters_on(false)");
    Code on = Make(OPCODES::BTLON, "B");
    on.back() = 0;
    BOOST_CHECK_EQUAL(Body(on), "entity_manager:random_encounters_on(true)");
}

BOOST_AUTO_TEST_CASE(TestFieldModuleOthers){
    BOOST_CHECK_EQUAL(Out(OPCODES::GAMEOVER, ""), "game_over()");
    BOOST_CHECK_EQUAL(Out(OPCODES::MPJPO, "B"), "Data.DisableGateways=true");
    BOOST_CHECK_EQUAL(Out(OPCODES::DSKCG, "B"), "-- DSKCG: there are no disks to change.");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundAreas){
    BOOST_CHECK_EQUAL(Out(OPCODES::BGON, "NBB"), "background2d:area_on(1, 2)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BGOFF, "NBB"), "background2d:area_off(1, 2)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BGCLR, "NB"), "background2d:area_clear(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BGROL, "NB"), "background2d:area_roll(1, 1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BGROL2, "NB"), "background2d:area_roll(1, -1)");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundLayers){
    BOOST_CHECK_EQUAL(Out(OPCODES::BGSCR, "NBss"), "background2d:set_layer_scroll(1, 2, 3)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BGPDH, "NBs"), "background2d:set_layer_depth(1, 2)");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundPalettes){
    BOOST_CHECK_EQUAL(Out(OPCODES::LDPAL, "NBBB"), "background2d:palette_load(1, 2, 4)");
    BOOST_CHECK_EQUAL(Out(OPCODES::STPAL, "NBBB"), "background2d:palette_store(1, 2, 4)");
    BOOST_CHECK_EQUAL(Out(OPCODES::CPPAL, "NBBB"), "background2d:palette_copy(1, 2, 4)");
    BOOST_CHECK_EQUAL(Out(OPCODES::RTPAL, "NNBBBB"), "background2d:palette_rotate(1, 2, 3, (4) + 1)");
    BOOST_CHECK_EQUAL(
      Out(OPCODES::STPLS, "BBBB"), "-- store palette 1 to position 2, start CLUT index 3, 5 entries"
    );
    BOOST_CHECK_EQUAL(
      Out(OPCODES::LDPLS, "BBBB"), "-- load palette 2 from position 1, start CLUT index 3, 5 entries"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldWalkmeshInstructions){
    BOOST_CHECK_EQUAL(Out(OPCODES::IDLCK, "wB"), "walkmesh:lock_walkmesh(1, true)");
    BOOST_CHECK_EQUAL(Out(OPCODES::SLIP, "B"), "entity_manager:set_line_slip(\"Door\", true)");
    BOOST_CHECK_EQUAL(Out(OPCODES::UC, "B"), "entity_manager:player_lock(true)");
    BOOST_CHECK_EQUAL(Out(OPCODES::LINON, "B"), "self.on = true");
    BOOST_CHECK_EQUAL(
      Out(OPCODES::SLINE, "NNNssssss"),
      "entity_manager:set_line(\"Door\", (1) / 128, (2) / 128, (3) / 128, (4) / 128, (5) / 128, (6) / 128)"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldModelInstructions){
    // The instructions of the models, with the operands 1, 2, 3... The values are what the decompiler writes now: the
    // positions are divided by 128, the animations of a model that is not known are "-1".
    BOOST_CHECK_EQUAL(Out(OPCODES::JOIN, "B"), "join_party(1)");  // JOIN
    BOOST_CHECK_EQUAL(Out(OPCODES::SPLIT, "NNNssBssBB"), "split_party(0.007812, 0.015625, 4.218750, 0.031250, 0.039062, 8.437500, 7)");  // SPLIT
    BOOST_CHECK_EQUAL(Out(OPCODES::BLINK, "B"), "self.Door:set_blinking(false)");  // BLINK
    BOOST_CHECK_EQUAL(Out(OPCODES::PMOVA, "B"), "move_to_party_member(self.Door, 1)");  // PMOVA
    BOOST_CHECK_EQUAL(Out(OPCODES::PDIRA, "B"), "face_party_member(self.Door, 1)");  // PDIRA
    BOOST_CHECK_EQUAL(Out(OPCODES::PTURA, "BBB"), "turn_to_party_member(self.Door, 1, Entity.CLOSEST, 0.0666667)");  // PTURA
    BOOST_CHECK_EQUAL(Out(OPCODES::TLKON, "B"), "self.Door:set_talkable(false)");  // TLKON
    BOOST_CHECK_EQUAL(Out(OPCODES::PC, "B"), "set_entity_to_character(\"Door\", 1)");  // PC
    BOOST_CHECK_EQUAL(Out(OPCODES::opCodeCHAR, "B"), "self.Door = entity_manager:get_entity(\"Door\")");  // CHAR
    BOOST_CHECK_EQUAL(Out(OPCODES::DFANM, "BB"), "self.Door:set_default_animation(\"-1\") -- speed 0.5 self.Door:play_animation(\"-1\")");  // DFANM
    BOOST_CHECK_EQUAL(Out(OPCODES::ANIME1, "BB"), "self.Door:play_animation(\"-1\") -- speed 0.5 self.Door:animation_sync()");  // ANIME1
    BOOST_CHECK_EQUAL(Out(OPCODES::VISI, "B"), "self.Door:set_visible(true)");  // VISI
    BOOST_CHECK_EQUAL(Out(OPCODES::XYZI, "NNsssw"), "self.Door:set_position(0.007812, 0.015625, 0.023438) -- triangle ID 4");  // XYZI
    BOOST_CHECK_EQUAL(Out(OPCODES::XYI, "NNssw"), "self.Door:set_position_xy(0.007812, 0.015625) -- triangle ID 3");  // XYI
    BOOST_CHECK_EQUAL(Out(OPCODES::XYZ, "NNsss"), "self.Door:set_position(0.007812, 0.015625, 0.023438)");  // XYZ
    BOOST_CHECK_EQUAL(Out(OPCODES::MOVE, "Nss"), "self.Door:move_to_position(0.007812, 0.015625) self.Door:move_sync()");  // MOVE
    BOOST_CHECK_EQUAL(Out(OPCODES::CMOVE, "Nss"), "self.Door:move_auto_animation(false) self.Door:move_auto_rotation(false) self.Door:move_to_position(0.007812, 0.015625) self.Door:move_sync() self.Door:move_auto_rotation(true) self.Door:move_auto_animation(true)");  // CMOVE
    BOOST_CHECK_EQUAL(Out(OPCODES::ANIMW, ""), "self.Door:animation_sync()");  // ANIMW
    BOOST_CHECK_EQUAL(Out(OPCODES::FMOVE, "Nss"), "self.Door:move_auto_animation(false) self.Door:move_to_position(0.007812, 0.015625) self.Door:move_sync() self.Door:move_auto_animation(true)");  // FMOVE
    BOOST_CHECK_EQUAL(Out(OPCODES::ANIME2, "BB"), "self.Door:play_animation(\"-1\") -- speed 0.5");  // ANIME2
    BOOST_CHECK_EQUAL(Out(OPCODES::ANIM_1, "BB"), "self.Door:play_animation_stop(\"-1\") -- speed 0.5");  // ANIM!1
    BOOST_CHECK_EQUAL(Out(OPCODES::CANIM1, "BBBB"), "self.Door:play_animation(\"-1\", 0.0666667, 0.1) -- speed 0.25");  // CANIM1
    BOOST_CHECK_EQUAL(Out(OPCODES::CANM_1, "BBBB"), "self.Door:play_animation_stop(\"-1\", 0.0666667, 0.1) -- speed 0.25");  // CANM!1
    BOOST_CHECK_EQUAL(Out(OPCODES::MSPED, "Nw"), "self.Door:set_move_auto_speed(0.000916)");  // MSPED
    BOOST_CHECK_EQUAL(Out(OPCODES::DIR, "BB"), "self.Door:set_rotation((Banks[1][2] / 0.711111))");  // DIR
    BOOST_CHECK_EQUAL(Out(OPCODES::TURNGEN, "NBBBB"), "self.Door:turn_to_direction(1.406250, Entity.CLOSEST, Entity.SMOOTH, 0.1) self.Door:turn_sync()");  // TURNGEN
    BOOST_CHECK_EQUAL(Out(OPCODES::TURN, "NBBBB"), "self.Door:turn_to_direction(721.406, Entity.DIRECT, Entity.SMOOTH, 0.1) self.Door:turn_sync()");  // TURN
    BOOST_CHECK_EQUAL(Out(OPCODES::ANIM_2, "BB"), "self.Door:play_animation_stop(\"-1\") -- speed 0.5 self.Door:animation_sync()");  // ANIM!2
    BOOST_CHECK_EQUAL(Out(OPCODES::CANIM2, "BBBB"), "self.Door:play_animation(\"-1\", 0.0666667, 0.1) -- speed 0.25 self.Door:animation_sync()");  // CANIM2
    BOOST_CHECK_EQUAL(Out(OPCODES::CANM_2, "BBBB"), "self.Door:play_animation_stop(\"-1\", 0.0666667, 0.1) -- speed 0.25 self.Door:animation_sync()");  // CANM!2
    BOOST_CHECK_EQUAL(Out(OPCODES::ASPED, "Nw"), "self.Door:set_animation_speed(0.0625)");  // ASPED
    BOOST_CHECK_EQUAL(Out(OPCODES::JUMP, "NNssww"), "self.Door:jump_to_position(0.007812, 0.015625, -1, 0.5, 3) -- 1 steps. self.Door:jump_sync()");  // JUMP
    BOOST_CHECK_EQUAL(Out(OPCODES::LADER, "NNssswBBBB"), "self.Door:linear_to_position(0.007812, 0.015625, 0.023438, 5, \"-1\", 9.843750, 4) -- Animation 6 -- Speed 8 self.Door:linear_sync()");  // LADER
    BOOST_CHECK_EQUAL(Out(OPCODES::OFST, "NNBsssw"), "self.Door:offset_to_position(0.015625, 0.023438, 0.03125, Entity.LINEAR, 0.166667)");  // OFST
    BOOST_CHECK_EQUAL(Out(OPCODES::OFSTW, ""), "self.Door:offset_sync()");  // OFSTW
    BOOST_CHECK_EQUAL(Out(OPCODES::TALKR, "NB"), "self.Door:set_talk_radius(0.007812)");  // TALKR
    BOOST_CHECK_EQUAL(Out(OPCODES::SLIDR, "NB"), "self.Door:set_solid_radius(0.007812)");  // SLIDR
    BOOST_CHECK_EQUAL(Out(OPCODES::SOLID, "B"), "if self.Door ~= nil then self.Door:set_solid(false) end");  // SOLID
    BOOST_CHECK_EQUAL(Out(OPCODES::TLKR2, "Nw"), "self.Door:set_talk_radius(0.007812)");  // TLKR2
    BOOST_CHECK_EQUAL(Out(OPCODES::FCFIX, "B"), "self.Door:set_direction_fixed(true)");  // FCFIX
    BOOST_CHECK_EQUAL(Out(OPCODES::ANIMB, ""), "self.Door:stop_animation()");  // ANIMB
    BOOST_CHECK_EQUAL(Out(OPCODES::TURNW, ""), "self.Door:turn_sync()");  // TURNW
}

BOOST_AUTO_TEST_CASE(TestFieldModelFlagsFollowTheOperand){
    // These instructions set a flag of the entity: the operand 0 and 1 give opposite values.
    for (int opcode : {int(OPCODES::BLINK), int(OPCODES::TLKON), int(OPCODES::VISI)}){
        Code off = Make(opcode, "B");
        off.back() = 0;
        Code on = Make(opcode, "B");
        const std::string zero = Body(off);
        const std::string one = Body(on);
        BOOST_CHECK_MESSAGE(zero != one, "opcode " << opcode);
        const bool zero_true = zero.find("true") != std::string::npos;
        const bool one_true = one.find("true") != std::string::npos;
        BOOST_CHECK_MESSAGE(zero_true != one_true, "opcode " << opcode << ": " << zero << " / " << one);
    }
}

namespace{

    // The decompiled script of an entity with two scripts, the first with the code f0 and the second one with f1 (each
    // ends with a RET). The second one is on_interact.
    std::string TwoScripts(const Code& f0, const Code& f1){
        std::vector<unsigned char> script(104, 0);
        script[0] = 0x02; script[1] = 0x05; script[2] = 1; script[9] = 2;
        script[32] = 'D'; script[33] = 'o'; script[34] = 'o'; script[35] = 'r';
        Code first = f0;
        first.push_back(0);
        Code second = f1;
        second.push_back(0);
        const unsigned second_offset = 104 + static_cast<unsigned>(first.size());
        for (size_t index = 0; index < 32; ++index){
            const unsigned offset = index == 0 ? 104 : second_offset;
            script[40 + index * 2] = offset & 0xFF;
            script[41 + index * 2] = offset >> 8;
        }
        script.insert(script.end(), first.begin(), first.end());
        script.insert(script.end(), second.begin(), second.end());
        script[4] = static_cast<unsigned char>(script.size());
        script[5] = static_cast<unsigned char>(script.size() >> 8);
        FieldScriptFormatter formatter;
        return FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    }

    // The byte of a request: the priority in the 3 upper bits and the index of the script in the 5 lower ones.
    unsigned char Request(int priority, int index){return static_cast<unsigned char>((priority << 5) | index);}

}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowRequestsOfScriptsOfAnEntity){
    const std::string script = TwoScripts({OPCODES::REQ, 0, Request(2, 1)}, {});
    BOOST_CHECK(Has(script, "script:request(Script.ENTITY, \"Door\", \"on_interact\", 2)"));
}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowRequestsThatWaitForTheScript){
    BOOST_CHECK(Has(
      TwoScripts({OPCODES::REQSW, 0, Request(3, 1)}, {}),
      "script:request_start_sync(Script.ENTITY, \"Door\", \"on_interact\", 3)"
    ));
    BOOST_CHECK(Has(
      TwoScripts({OPCODES::REQEW, 0, Request(4, 1)}, {}),
      "script:request_end_sync(Script.ENTITY, \"Door\", \"on_interact\", 4)"
    ));
}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowRequestsOfScriptsThatDoNotExistAreComments){
    // Some original scripts ask for a script that the entity doesn't have: it is a comment, not an error of the
    // decompiler.
    BOOST_CHECK(Has(
      TwoScripts({OPCODES::REQ, 0, Request(2, 31)}, {}), "-- ERROR call to non existing function index 31"
    ));
    BOOST_CHECK(Has(TwoScripts({OPCODES::REQ, 5, Request(2, 1)}, {}), "-- ERROR call to non existing function index 1"));
    BOOST_CHECK(Has(TwoScripts({OPCODES::REQSW, 0, Request(2, 30)}, {}), "non existing function index 30"));
    BOOST_CHECK(Has(TwoScripts({OPCODES::REQEW, 0, Request(2, 29)}, {}), "non existing function index 29"));
}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowReturnToAScript){
    // RETTO goes on with another script of the same entity, and ends this one.
    const std::string script = TwoScripts({}, {OPCODES::RETTO, Request(2, 0)});
    BOOST_CHECK(Has(script, "script:request(Script.ENTITY, \"Door\", \"on_start\", 2)"));
    BOOST_CHECK(!Has(script, "on_update_finished"));
}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowReturnToAScriptWithTheLastPriorityReplacesTheMainLoop){
    const std::string script = TwoScripts({}, {OPCODES::RETTO, Request(7, 0)});
    BOOST_CHECK(Has(script, "self.on_update_finished = true"));
    BOOST_CHECK(Has(script, "\"on_start\", 7)"));
}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowReturnToAScriptThatDoesNotExist){
    BOOST_CHECK(Has(TwoScripts({}, {OPCODES::RETTO, Request(2, 20)}), "-- ERROR call to non existing function index 20"));
}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowPartyRequests){
    // The slot of the party, the priority, and the script: the script 1 is the interaction.
    BOOST_CHECK_EQUAL(Body({OPCODES::PREQ, 2, Request(1, 1)}), "party_request(2, \"on_interact\", 1, \"request\")");
    BOOST_CHECK_EQUAL(Body({OPCODES::PRQSW, 2, Request(1, 3)}), "party_request(2, \"script_3\", 1, \"start_sync\")");
    BOOST_CHECK_EQUAL(Body({OPCODES::PRQEW, 0, Request(6, 0)}), "party_request(0, \"script_0\", 6, \"end_sync\")");
}

BOOST_AUTO_TEST_CASE(TestFieldControlFlowWaitIsInSecondsOf30Frames){
    BOOST_CHECK_EQUAL(Body({OPCODES::WAIT, 30, 0}), "script:wait(1)");
    BOOST_CHECK_EQUAL(Body({OPCODES::WAIT, 45, 0}), "script:wait(1.5)");
    BOOST_CHECK_EQUAL(Body({OPCODES::WAIT, 0, 0}), "script:wait(0)");
    // 16 bit frames.
    BOOST_CHECK_EQUAL(Body({OPCODES::WAIT, 0x2C, 0x01}), "script:wait(10)");
}

namespace{

    // MENU: two banks (0, so constants), the menu and its parameter.
    std::string Menu(int menu, int parameter){
        return Body({OPCODES::MENU, 0, static_cast<unsigned char>(menu), static_cast<unsigned char>(parameter)});
    }

}

BOOST_AUTO_TEST_CASE(TestFieldWindowMenusThatOpenScreens){
    BOOST_CHECK_EQUAL(Menu(0x05, 0), "ending_credits()");
    BOOST_CHECK_EQUAL(Menu(0x09, 0), "open_menu(\"party\")");
    BOOST_CHECK_EQUAL(Menu(0x0E, 0), "open_menu(\"save\")");
    BOOST_CHECK_EQUAL(Menu(0x08, 12), "open_shop(12)");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowNameMenuNamesAChocoboFromParameter100){
    BOOST_CHECK_EQUAL(Menu(0x06, 3), "name_character(3)");
    BOOST_CHECK_EQUAL(Menu(0x06, 99), "name_character(99)");
    BOOST_CHECK_EQUAL(Menu(0x06, 100), "name_chocobo()");
    BOOST_CHECK_EQUAL(Menu(0x06, 200), "name_chocobo()");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowFormPartyMenu){
    // Zero is a party of any size, 1 to 3 ask for that size, and 4 to 8 are the teams of the last dungeon.
    BOOST_CHECK_EQUAL(Menu(0x07, 0), "Party.choose_party()");
    BOOST_CHECK_EQUAL(Menu(0x07, 2), "Party.choose_party(2)");
    BOOST_CHECK_EQUAL(Menu(0x07, 8), "Party.choose_party(8)");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowMateriaMenus){
    BOOST_CHECK_EQUAL(Menu(0x0F, 0), "Party.steal_materia()");
    BOOST_CHECK_EQUAL(Menu(0x10, 0), "Party.return_stolen_materia()");
    BOOST_CHECK_EQUAL(Menu(0x11, 4), "Characters.unequip_materia(4)");
    BOOST_CHECK_EQUAL(Menu(0x12, 4), "Characters.remove_materia(4)");
    BOOST_CHECK_EQUAL(Menu(0x13, 4), "Characters.restore_materia(4)");
    BOOST_CHECK_EQUAL(Menu(0x16, 5), "Party.check_special_materia(5)");
    BOOST_CHECK_EQUAL(Menu(0x17, 5), "Party.make_special_materia(5)");
    BOOST_CHECK_EQUAL(Menu(0x18, 0), "Party.record_levels()");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowOtherMenus){
    BOOST_CHECK_EQUAL(Menu(0x19, 0), "-- MENU 25: nothing to do.");
    BOOST_CHECK_EQUAL(Menu(0x40, 7), "-- Unknown menu 64 (7)");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowMenuWithAVariableIsDispatchedWhenRunning){
    // The bank 1: the menu and its parameter are read from the variables when the field runs.
    const std::string text = Body({OPCODES::MENU, 0x11, 0x05, 0x07});
    BOOST_CHECK(text.find("dispatch_menu(") == 0);
}

BOOST_AUTO_TEST_CASE(TestFieldWindowSpecialWindows){
    BOOST_CHECK_EQUAL(Out(OPCODES::WSIZW, "Bwwww"), "dialog:dialog_open(\"1\", 2, 3, 4, 5) -- WSIZW");
    // WSPCL: the type 1 is a timer, 2 a number and anything else is neither.
    BOOST_CHECK_EQUAL(
      Body({OPCODES::WSPCL, 1, 1, 10, 20}), "dialog:set_numeric(\"1\", true, true) -- x: 10, y: 20"
    );
    BOOST_CHECK_EQUAL(
      Body({OPCODES::WSPCL, 1, 2, 10, 20}), "dialog:set_numeric(\"1\", true, false) -- x: 10, y: 20"
    );
    BOOST_CHECK_EQUAL(
      Body({OPCODES::WSPCL, 1, 0, 10, 20}), "dialog:set_numeric(\"1\", false, false) -- x: 10, y: 20"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldWindowModeCanBeClosedUnlessTheOperandIs1){
    BOOST_CHECK_EQUAL(Body({OPCODES::WMODE, 1, 0, 1}), "dialog:set_mode(\"1\", 0, false)");
    BOOST_CHECK_EQUAL(Body({OPCODES::WMODE, 1, 0, 0}), "dialog:set_mode(\"1\", 0, true)");
}

BOOST_AUTO_TEST_CASE(TestFieldWindowTimerIsInSeconds){
    // STTIM: two bytes of banks, then the hours, minutes and seconds.
    BOOST_CHECK_EQUAL(
      Body({OPCODES::STTIM, 0, 0, 1, 2, 3}), "Timer.set(3600 * (1) + 60 * (2) + (3))"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldWindowNumberOfAVariable){
    // WNUMB: the bank, the window, the address of the value and the digits.
    const std::string text = Body({OPCODES::WNUMB, 0x10, 2, 7, 0, 0, 0, 5});
    BOOST_CHECK(text.find("dialog:set_number(") == 0);
}

BOOST_AUTO_TEST_CASE(TestFieldWindowTutorialOfAFieldWithoutOneIsATodo){
    BOOST_CHECK_EQUAL(Out(OPCODES::TUTOR, "B"), "-- UNIMPLMENTED INSTRUCTION: \"TUTOR\")");
}

BOOST_AUTO_TEST_CASE(TestFieldMoreParty){
    // What the decompiler writes now, with the operands 1, 2, 3...
    BOOST_CHECK_EQUAL(Out(OPCODES::HMPMAX1, ""), "restore_party()");
    BOOST_CHECK_EQUAL(Out(OPCODES::HMPMAX2, ""), "restore_party()");
    BOOST_CHECK_EQUAL(Out(OPCODES::HMPMAX3, ""), "restore_party()");
    BOOST_CHECK_EQUAL(Out(OPCODES::MHMMX, ""), "restore_all_characters()");
    BOOST_CHECK_EQUAL(Out(OPCODES::MPU, "NBw"), "change_party_mp(1, (2))");
    BOOST_CHECK_EQUAL(Out(OPCODES::MPD, "NBw"), "change_party_mp(1, -(2))");
    BOOST_CHECK_EQUAL(Out(OPCODES::HPU, "NBw"), "change_party_hp(1, (2))");
    BOOST_CHECK_EQUAL(Out(OPCODES::HPD, "NBw"), "change_party_hp(1, -(2))");
    BOOST_CHECK_EQUAL(Out(OPCODES::STITM, "NwB"), "Inventory.add_item(1, 2)");
    BOOST_CHECK_EQUAL(Out(OPCODES::DLITM, "NwB"), "Inventory.remove_item(1, 2)");
    BOOST_CHECK_EQUAL(Out(OPCODES::SMTRA, "NNBBBB"), "Materia.add(1, 262914)");
    BOOST_CHECK_EQUAL(Out(OPCODES::DMTRA, "NNBBBBB"), "-- DMTRA: it does nothing in the PC version.");
    BOOST_CHECK_EQUAL(Out(OPCODES::CMTRA, "NNNBBBBBB"), "-- UNIMPLMENTED INSTRUCTION: \"CMTRA\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::CHGLD, "NBB"), "Inventory.money_to_banks(0, 0, 1, 2)");
}

BOOST_AUTO_TEST_CASE(TestFieldMoreBackgroundPalettes){
    // What the decompiler writes now, with the operands 1, 2, 3...
    BOOST_CHECK_EQUAL(Out(OPCODES::MPPAL, "NNNBBBBBBB"), "background2d:palette_multiply(1, 2, 3, 8, 6, 5, 4)");
    BOOST_CHECK_EQUAL(Out(OPCODES::ADPAL, "NNNBBBBBB"), "background2d:palette_add(1, 2, 5, 4, 3, 7)");
    BOOST_CHECK_EQUAL(Out(OPCODES::MPPAL2, "NNNBBBBBB"), "background2d:palette_multiply(1, 2, 0, 7, 5, 4, 3)");
    BOOST_CHECK_EQUAL(Out(OPCODES::CPPAL2, "BBBBBBB"), "background2d:palette_copy_colors(3, 5, 4, Banks[1][6], (Banks[2][7]) + 1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::ADPAL2, "BBBBBBBBBB"), "background2d:palette_add_colors(4, 5, 6, (Banks[3][10]) + 1, Banks[2][9], 8, Banks[1][7])");
    BOOST_CHECK_EQUAL(Out(OPCODES::RTPAL2, "BBBBBBB"), "-- UNIMPLMENTED INSTRUCTION: \"RTPAL2\")");
}

BOOST_AUTO_TEST_CASE(TestFieldMoreMedia){
    // What the decompiler writes now, with the operands 1, 2, 3...
    BOOST_CHECK_EQUAL(Out(OPCODES::MULCK, "B"), "music_lock(true)");
    BOOST_CHECK_EQUAL(Out(OPCODES::BMUSC, "B"), "audio_manager:set_battle_track_id(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::PMVIE, "B"), "movie_player:set(\"fship2n\", 1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::MOVIE, ""), "movie_player:play()");
    BOOST_CHECK_EQUAL(Out(OPCODES::FMUSC, "B"), "set_resume_music(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::CMUSC, "BBBBBBB"), "change_map_music(1, 3, 4)");
}

BOOST_AUTO_TEST_CASE(TestFieldMoreModulePrepare){
    // What the decompiler writes now, with the operands 1, 2, 3...
    BOOST_CHECK_EQUAL(Out(OPCODES::PMJMP, "w"), "-- Prepare map change");
    BOOST_CHECK_EQUAL(Out(OPCODES::PMJMP2, ""), "-- Prepare map change 2");
}

namespace{

    // The decompiled code of the first script of the entity, without the lines of the comment with the instructions.
    std::string Lines(const Code& code){
        const std::string out = Decompile(code);
        const size_t from = out.find("]]") + 2;
        const size_t to = out.find("do return 0 end", from);
        std::string text = out.substr(from, to - from);
        std::string result;
        std::string line;
        for (char c : text + "\n"){
            if (c == '\n'){
                size_t first = line.find_first_not_of(' ');
                if (first != std::string::npos) result += line.substr(first) + "|";
                line.clear();
            }
            else line += c;
        }
        return result;
    }

    // IFUB 16 == 5 (a constant against a constant), then the jump to the false target.
    Code If(unsigned char jump){return {0x14, 0x00, 0x10, 0x05, 0x00, jump};}

    // A statement of 4 bytes: bank 1 variable 32 = value.
    Code Set(unsigned char value){return {0x80, 0x10, 0x20, value};}

    Code Join(std::initializer_list<Code> parts){
        Code all;
        for (const Code& part : parts) all.insert(all.end(), part.begin(), part.end());
        return all;
    }

}

BOOST_AUTO_TEST_CASE(TestFieldControlStructureIf){
    // A statement after the structure, as in the scripts of the game.
    BOOST_CHECK_EQUAL(
      Lines(Join({If(5), Set(1), Set(9)})), "if (16 == 5) then|Banks[1][32] = 1|end|Banks[1][32] = 9|"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldByteComparisonsOfWordBanksReadTheLowByte){
    // IFUB with the variables 8 and 18 of the bank 6, which holds words.
    BOOST_CHECK_EQUAL(
      Lines(Join({Code{0x14, 0x66, 0x08, 0x12, 0x00, 5}, Set(1), Set(9)})),
      "if ((Banks[6][8] % 256) == (Banks[6][18] % 256)) then|Banks[1][32] = 1|end|Banks[1][32] = 9|"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldControlStructureIfElseUsesAGotoForTheJumpOverTheElse){
    // IFUB (false: go to the else), the body, JMPF over the else, the else. It is not written as else but with a goto
    // and a label, which is still valid Lua and does the same.
    const Code code = Join({If(7), Set(1), Code{0x10, 5}, Set(2), Set(9)});
    BOOST_CHECK_EQUAL(
      Lines(code),
      "if (16 == 5) then|Banks[1][32] = 1|goto label_0x78|end|Banks[1][32] = 2|::label_0x78::|Banks[1][32] = 9|"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldControlStructureLoopsOfOnStartAreNotWritten){
    // IFUB (false: leave), the body, JMPB to the condition. The scripts on_start can't loop for ever (the game would not
    // start), so the jump back is commented, and a wait is added to the loops of the other scripts.
    const Code code = Join({If(7), Set(1), Code{0x12, 10}, Set(9)});
    BOOST_CHECK_EQUAL(
      Lines(code),
      "::label_0x68::|if (16 == 5) then|Banks[1][32] = 1|-- HACK: Yield control for possible infinite loop|"
      "script:wait(0)|-- No infinite loops in the on_start script.|-- goto label_0x68|end|Banks[1][32] = 9|"
    );
}

namespace{

    // The lines of the second script of an entity (on_interact), without the indentation and the comment with the
    // instructions, joined with |.
    std::string SecondScript(const Code& code){
        const std::string out = TwoScripts({}, code);
        std::istringstream in(out.substr(out.find("on_interact")));
        std::string line, result;
        bool comment = false;
        while (std::getline(in, line)){
            const size_t first = line.find_first_not_of(' ');
            if (first == std::string::npos) continue;
            line = line.substr(first);
            if (line == "--[[") comment = true;
            if (!comment) result += line + "|";
            if (line == "]]") comment = false;
        }
        return result;
    }

}

BOOST_AUTO_TEST_CASE(TestFieldControlStructureLoopsOfOtherScriptsYieldAndJumpBack){
    // IFUB (false: leave), the body, JMPB to the condition. The loop of a script that is not on_start is written, as an
    // if and a goto back, with a wait so that it doesn't hang the game.
    BOOST_CHECK_EQUAL(
      SecondScript(Join({If(7), Set(1), Code{0x12, 10}, Set(9)})),
      "on_interact = function(self)|::label_0x69::|if (16 == 5) then|Banks[1][32] = 1|"
      "-- HACK: Yield control for possible infinite loop|script:wait(0)|goto label_0x69|end|Banks[1][32] = 9|"
      "do return 0 end|end,|}|"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldControlStructureElseOfASecondScript){
    BOOST_CHECK_EQUAL(
      SecondScript(Join({If(7), Set(1), Code{0x10, 5}, Set(2), Set(9)})),
      "on_interact = function(self)|if (16 == 5) then|Banks[1][32] = 1|goto label_0x79|end|Banks[1][32] = 2|"
      "::label_0x79::|Banks[1][32] = 9|do return 0 end|end,|}|"
    );
}

namespace{

    // A script of an entity with blocks of code one after the other, and the block where each of the 32 slots starts.
    std::string Blocks(const std::vector<Code>& blocks, const std::vector<int>& slots, const std::string& name = "Door"){
        std::vector<unsigned char> script(104, 0);
        script[0] = 0x02; script[1] = 0x05; script[2] = 1; script[9] = 2;
        for (size_t i = 0; i < name.size() && i < 8; ++ i) script[32 + i] = name[i];
        std::vector<unsigned> starts;
        unsigned at = 104;
        for (const Code& block : blocks){
            starts.push_back(at);
            at += static_cast<unsigned>(block.size());
        }
        for (size_t index = 0; index < 32; ++index){
            const unsigned start = starts[index < slots.size() ? slots[index] : slots.back()];
            script[40 + index * 2] = start & 0xFF;
            script[41 + index * 2] = start >> 8;
        }
        for (const Code& block : blocks) script.insert(script.end(), block.begin(), block.end());
        script[4] = static_cast<unsigned char>(script.size());
        script[5] = static_cast<unsigned char>(script.size() >> 8);
        FieldScriptFormatter formatter;
        return FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    }

}

BOOST_AUTO_TEST_CASE(TestFieldScriptsWithTheSameCodeAreAliases){
    // The slots 1 and 2 start at the same code: the second is a name for the first.
    const std::string script = Blocks({{0}, {OPCODES::WAIT, 30, 0, 0}, {0}}, {0, 1, 1, 2});
    BOOST_CHECK(Has(script, "on_interact = function(self)"));
    BOOST_CHECK(Has(script, "EntityContainer[\"Door\"].script_2 = EntityContainer[\"Door\"].on_interact"));
    BOOST_CHECK(!Has(script, "script_2 = function"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptWithoutAReturnRunsIntoTheNextOne){
    // The script 1 ends where the script 2 starts and has no return: it goes on in it.
    const std::string script = Blocks({{0}, {OPCODES::WAIT, 30, 0}, {OPCODES::WAIT, 60, 0, 0}, {0}}, {0, 1, 2, 3});
    BOOST_CHECK(Has(script, "return EntityContainer[\"Door\"].script_2(self)"));
    BOOST_CHECK(Has(script, "script:wait(2)"));
}

BOOST_AUTO_TEST_CASE(TestFieldLineEventsCheckThatTheLineIsOn){
    // The first script has a LINE instruction, so the entity is a line and its slots are its events.
    const Code line = {OPCODES::LINE, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 0};
    const std::string script = Blocks({line, {0}, {OPCODES::WAIT, 30, 0, 0}, {0}}, {0, 1, 2, 2, 3});
    BOOST_CHECK(Has(script, "on_approach = function(self)"));
    BOOST_CHECK(Has(script, "if self.on ~= nil and self.on == false then"));
    // The event that has the code of another one calls it, if the line is on.
    BOOST_CHECK(Has(script, "EntityContainer[\"Door\"].on_cross = function(self, ...)"));
    BOOST_CHECK(Has(script, "return EntityContainer[\"Door\"].on_approach(self, ...)"));
}

BOOST_AUTO_TEST_CASE(TestFieldScriptWithSlotsOutOfOrderIsAnErrorNotAHang){
    // The slot 1 starts after the slot 2: the scripts must be in order. The decompiler used to loop for ever (and then
    // crash) with this.
    BOOST_CHECK_THROW(
      Blocks({{0}, {OPCODES::WAIT, 30, 0, 0}, {0}}, {0, 2, 1, 1, 2}), ScriptHeaderInvalidException
    );
}

BOOST_AUTO_TEST_CASE(TestFieldCodeGeneratorFormatsBooleans){
    BOOST_CHECK_EQUAL(FieldCodeGenerator::FormatBool(0), "false");
    BOOST_CHECK_EQUAL(FieldCodeGenerator::FormatBool(1), "true");
    BOOST_CHECK_EQUAL(FieldCodeGenerator::FormatBool(255), "true");
    BOOST_CHECK_EQUAL(FieldCodeGenerator::FormatInvertedBool(0), "true");
    BOOST_CHECK_EQUAL(FieldCodeGenerator::FormatInvertedBool(1), "false");
}

BOOST_AUTO_TEST_CASE(TestFieldCodeGeneratorNotImplementedInstructionsAreComments){
    BOOST_CHECK_EQUAL(
      FieldCodeGenerator::FormatInstructionNotImplemented("Cloud", 0x68, 0x2A),
      "-- log:log(\"In entity \\\"Cloud\\\", address 0x00000068: instruction 0x002a not implemented\")"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldCodeGeneratorDirectorStartsByPlacingThePlayer){
    // The entity called Director sets the camera on the player when the field starts.
    const std::string script = Blocks({{0}}, {0}, "Director");
    BOOST_CHECK(Has(script, "place_player_at_map_entry(\"Cloud\")"));
    BOOST_CHECK(Has(script, "background2d:autoscroll_to_entity(entity_manager:get_entity(\"Cloud\"))"));
    // Other entities don't.
    BOOST_CHECK(!Has(Blocks({{0}}, {0}), "place_player_at_map_entry"));
}

BOOST_AUTO_TEST_CASE(TestFieldCodeGeneratorWindowDefaults){
    BOOST_CHECK_EQUAL(FieldCodeGenerator::DEFAULT_WINDOW_X, 16);
    BOOST_CHECK_EQUAL(FieldCodeGenerator::DEFAULT_WINDOW_Y, 176);
    BOOST_CHECK_EQUAL(FieldCodeGenerator::DEFAULT_WINDOW_WIDTH, 288);
    BOOST_CHECK_EQUAL(FieldCodeGenerator::DEFAULT_WINDOW_HEIGHT, 56);
}

BOOST_AUTO_TEST_CASE(TestFieldMathWordOperationsOfAVariable){
    // The 16 bit operations: the variable 32 of the bank 1 and the value 261.
    BOOST_CHECK_EQUAL(Body({OPCODES::MINUS2, BANKS, VAR, 5, 1}), "Banks[1][32] = Banks[1][32] - 261");
    BOOST_CHECK_EQUAL(Body({OPCODES::DIV2, BANKS, VAR, 5, 1}), "Banks[1][32] = math_div(Banks[1][32], 261)");
    BOOST_CHECK_EQUAL(Body({OPCODES::MOD2, BANKS, VAR, 5, 1}), "Banks[1][32] = Banks[1][32] % 261");
    BOOST_CHECK_EQUAL(Body({OPCODES::AND2, BANKS, VAR, 5, 1}), "Banks[1][32] = bit_and(Banks[1][32], 261)");
    BOOST_CHECK_EQUAL(Body({OPCODES::OR2, BANKS, VAR, 5, 1}), "Banks[1][32] = bit_or(Banks[1][32], 261)");
    BOOST_CHECK_EQUAL(Body({OPCODES::INC2, 0x01, VAR}), "Banks[1][32] = Banks[1][32] + 1");
    BOOST_CHECK_EQUAL(Body({OPCODES::DEC2, 0x01, VAR}), "Banks[1][32] = Banks[1][32] - 1");
}

BOOST_AUTO_TEST_CASE(TestFieldMathWordSaturatedOperations){
    // They stop at 32767 and at 0 (as the byte ones do at 255 and 0).
    BOOST_CHECK_EQUAL(
      Body({OPCODES::INC2_, 0x01, VAR}),
      "Banks[1][32] = Banks[1][32] + 1 if (Banks[1][32] > 32767) then Banks[1][32] = 32767 end"
    );
    BOOST_CHECK_EQUAL(
      Body({OPCODES::DEC2_, 0x01, VAR}),
      "Banks[1][32] = Banks[1][32] - 1 if (Banks[1][32] < 0) then Banks[1][32] = 0 end"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldQueriesOfThePartyAreConditions){
    // The conditions of IFPRTYQ and IFMEMBQ are functions of the engine that are called with the character.
    BOOST_CHECK_EQUAL(Out(OPCODES::IFPRTYQ, "BB"), "if (IFPRTYQ(1)) then end -- clean-up");
    BOOST_CHECK_EQUAL(Out(OPCODES::IFMEMBQ, "BB"), "if (IFMEMBQ(1)) then end -- clean-up");
}

BOOST_AUTO_TEST_CASE(TestFieldWordComparisonsWithLongJumps){
    // The comparisons of words and the ones with a long jump are written like the short ones.
    BOOST_CHECK_EQUAL(Out(OPCODES::IFUBL, "NBBBw"), "if (1 < 2) then end -- clean-up");
    BOOST_CHECK_EQUAL(Out(OPCODES::IFSWL, "NwwBw"), "if (1 < 2) then end -- clean-up");
    BOOST_CHECK_EQUAL(Out(OPCODES::IFUW, "NwwBB"), "if (1 < 2) then end -- clean-up");
    BOOST_CHECK_EQUAL(Out(OPCODES::IFUWL, "NwwBw"), "if (1 < 2) then end -- clean-up");
}

BOOST_AUTO_TEST_CASE(TestFieldLongJumpBackIsALoopThatYields){
    const std::string text = Out(OPCODES::JMPBL, "w");
    BOOST_CHECK(Has(text, "-- HACK: Yield control for possible infinite loop"));
    BOOST_CHECK(Has(text, "script:wait(0)"));
}

BOOST_AUTO_TEST_CASE(TestFieldInstructionsThatAreNotImplementedAreMarked){
    BOOST_CHECK_EQUAL(Out(OPCODES::BITXOR, "NBB"), "-- UNIMPLMENTED INSTRUCTION: \"BITXOR\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::LBYTE, "NBB"), "-- UNIMPLMENTED INSTRUCTION: \"LBYTE\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::HBYTE, "NBw"), "-- UNIMPLMENTED INSTRUCTION: \"HBYTE\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::GWCOL, "NNBBBB"), "-- UNIMPLMENTED INSTRUCTION: \"GWCOL\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::SLDR2, "Nw"), "-- UNIMPLMENTED INSTRUCTION: \"SLDR2\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::CHMPH, "BBB"), "-- UNIMPLMENTED INSTRUCTION: \"CHMPH\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::SETX, "BBBBBB"), "-- UNIMPLMENTED INSTRUCTION: \"SETX\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::GETX, "BBBBBB"), "-- UNIMPLMENTED INSTRUCTION: \"GETX\")");
    BOOST_CHECK_EQUAL(Out(OPCODES::SEARCHX, "BBBBBBBBBB"), "-- UNIMPLMENTED INSTRUCTION: \"SEARCHX\")");
}

BOOST_AUTO_TEST_CASE(TestFieldOtherInstructions){
    BOOST_CHECK_EQUAL(Out(OPCODES::RDMSD, "NB"), "-- RDMSD: the random generator is seeded by the engine");
    BOOST_CHECK_EQUAL(Out(OPCODES::LSTMP, "NB"), "-- LSTMP without a destination");
    BOOST_CHECK_EQUAL(Out(OPCODES::CKITM, "NwB"), "Banks[0][2] = Inventory.get_item_quantity(1)");
    BOOST_CHECK_EQUAL(Out(OPCODES::CHMST, "NB"), "1 = audio_manager:is_music_playing() and 1 or 0");
    BOOST_CHECK_EQUAL(Out(OPCODES::GTPYE, "NNBBB"), "1 = Party[1] or 255 2 = Party[2] or 255 3 = Party[3] or 255");
    BOOST_CHECK_EQUAL(
      Out(OPCODES::AKAO, "NNNBBwwww"), "-- Unknown akao operation AKAO(0x01, 2, 3, 4, 5, 6)"
    );
}

BOOST_AUTO_TEST_CASE(TestFieldEntityNameOf8CharactersIsNotRunTogetherWithWhatFollows){
    // The name has 8 bytes and no terminator: it used to be read as a C string, with the bytes after it.
    const std::string script = Blocks({{0}}, {0}, "ABCDEFGH");
    BOOST_CHECK(Has(script, "EntityContainer[\"ABCDEFGH\"] = {"));
}
