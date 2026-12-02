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
#include <iostream>
#include <sstream>
#include <vector>
#include "installer/decompiler/ControlFlow.h"
#include "installer/decompiler/world/WorldEngine.h"

namespace{

    typedef std::vector<unsigned> Words;

    // A world script: the table of 256 entries (type and pointer, only the entry 1 is used and points to the start of the
    // code), and the code as 16 bit words.
    std::vector<unsigned char> Script(const Words& code, int type = 1){
        std::vector<unsigned char> data(1024, 0);
        data[4] = static_cast<unsigned char>(type);
        for (unsigned word : code){
            data.push_back(word & 0xFF);
            data.push_back((word >> 8) & 0xFF);
        }
        return data;
    }

    std::string Decompile(const Words& code){
        WorldEngine engine(1);
        InstVec instructions;
        std::unique_ptr<Disassembler> disassembler = engine.GetDisassembler(instructions);
        disassembler->Open(Script(code));
        disassembler->Disassemble();
        ControlFlow control_flow(instructions, engine);
        control_flow.CreateGroups();
        std::ostringstream output;
        std::unique_ptr<CodeGenerator> generator = engine.GetCodeGenerator(instructions, output);
        generator->Generate(instructions, control_flow.GetGraph());
        return output.str();
    }

}

namespace{

    bool Has(const Words& code, const std::string& statement){
        const std::string text = Decompile(code);
        BOOST_CHECK_MESSAGE(text.find(statement) != std::string::npos, statement << " is not in:\n" << text);
        return text.find(statement) != std::string::npos;
    }

    // A script that pushes the constants and runs the instruction. The return is added.
    Words WithConstants(const std::vector<unsigned>& constants, unsigned opcode){
        Words code;
        for (unsigned constant : constants){code.push_back(0x110); code.push_back(constant);}
        code.push_back(opcode);
        code.push_back(0x203);
        return code;
    }

    // A script that writes an operation of the constants to the variable 12.
    Words Operation(const std::vector<unsigned>& constants, unsigned opcode){
        Words code = {0x118, 12};
        for (unsigned constant : constants){code.push_back(0x110); code.push_back(constant);}
        code.push_back(opcode);
        code.push_back(0xE0);
        code.push_back(0x203);
        return code;
    }

}

BOOST_AUTO_TEST_CASE(TestWorldScriptWriteToTheBanks){
    // The address is pushed first, then the value, and the write instruction takes both.
    Has({0x118, 12, 0x110, 7, 0xE0, 0x203}, "Write(12, 7);");
    Has({0x11c, 3, 0x110, 9, 0xE0, 0x203}, "WriteWord(3, 9);");
    Has({0x114, 3, 0x110, 1, 0xE0, 0x203}, "WriteBit(3, 1);");
    Has({0x119, 3, 0x110, 9, 0xE0, 0x203}, "WriteLocal(3, 9);");
    Has({0x11d, 3, 0x110, 9, 0xE0, 0x203}, "WriteLocal(3, 9);");
    Has({0x11b, 3, 0x110, 9, 0xE0, 0x203}, "WriteSpecial(3, 9);");
    Has({0x110, 5, 0x110, 9, 0xE0, 0x203}, "Write(5, 9);");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptReadsOfTheBanksAreValues){
    Has({0x118, 12, 0x118, 13, 0xE0, 0x203}, "Write(12, Read(13));");
    Has({0x118, 12, 0x11c, 13, 0xE0, 0x203}, "Write(12, ReadWord(13));");
    Has({0x118, 12, 0x114, 13, 0xE0, 0x203}, "Write(12, ReadBit(13));");
    Has({0x118, 12, 0x119, 13, 0xE0, 0x203}, "Write(12, ReadLocal(13));");
    Has({0x118, 12, 0x11b, 13, 0xE0, 0x203}, "Write(12, ReadSpecial(13));");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptArithmetic){
    Has(Operation({1, 2}, 0x40), "Write(12, (1 + 2));");
    Has(Operation({5, 2}, 0x41), "Write(12, (5 - 2));");
    Has(Operation({3, 4}, 0x30), "Write(12, (3 * 4));");
    Has(Operation({16, 2}, 0x51), "Write(12, math.floor(16 / 2 ^ 2));");
    Has(Operation({6, 3}, 0x80), "Write(12, BitAnd(6, 3));");
    Has(Operation({6, 3}, 0xA0), "Write(12, BitOr(6, 3));");
    Has(Operation({5}, 0x15), "Write(12, (-5));");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptComparisonsAreBooleans){
    Has(Operation({1, 2}, 0x60), "(1 < 2)");
    Has(Operation({1, 2}, 0x61), "(1 > 2)");
    Has(Operation({1, 2}, 0x62), "(1 <= 2)");
    Has(Operation({1, 2}, 0x63), "(1 >= 2)");
    Has(Operation({1, 2}, 0x70), "(1 == 2)");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptDistancesAndUnknownFunction){
    Has(Operation({5}, 0x18), "DistanceToPoint(5)");
    Has(Operation({5}, 0x19), "DistanceToEntity(5)");
    Has(Operation({5}, 0x1B), "UnknownFunction1B(5)");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptKernelCallsTakeTheirParametersFromTheStack){
    Has(WithConstants({5}, 0x33E), "SetWorldMusic(5);");
    Has(WithConstants({4}, 0x317), "TriggerBattle(4);");
    Has(WithConstants({1}, 0x32B), "SetBattleLock(1);");
    Has(WithConstants({30}, 0x305), "SetWaitFrames(30);");
    // The sound effect has an operand word after the opcode, that the stack value is used instead of.
    Has({0x110, 7, 0x31D, 0, 0x203}, "PlaySoundEffect(7);");
    Has(WithConstants({90}, 0x328), "SetActiveEntityDirection(90);");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptKernelCallsWithSeveralParametersKeepTheirOrder){
    // The first parameter is pushed first, so it is the deepest in the stack.
    Has(WithConstants({1, 2}, 0x348), "FadeIn(1, 2);");
    Has(WithConstants({1, 2}, 0x33B), "FadeOut(1, 2);");
    Has(WithConstants({10, 20, 30, 40}, 0x324), "SetWindowDimensions(10, 20, 30, 40);");
    Has(WithConstants({3, 4}, 0x333), "FaceEntity(3, 4);");
    Has(WithConstants({3, 4}, 0x308), "SetActiveEntityMeshCoordinates(3, 4);");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptKernelCallsWithoutParameters){
    Has({0x306, 0x203}, "Wait();");
    Has({0x32D, 0x203}, "WaitForWindowReady();");
    Has({0x32E, 0x203}, "WaitForMessageAcknowledge();");
    Has({0x331, 0x203}, "LeaveVehicle();");
    Has({0x332, 0x203}, "RemoveActiveEntity();");
    Has({0x30D, 0x203}, "UndoActiveEntityMovement();");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptNamesTheValuesOfSomeCalls){
    Has(WithConstants({3}, 0x300), "LoadModel(3); -- Highwind");
    Has(WithConstants({0}, 0x300), "LoadModel(0); -- Cloud");
    Has(WithConstants({99}, 0x300), "LoadModel(99); -- ??");
    Has(WithConstants({1}, 0x34B), "SetChocoboType(\"green\");");
    Has(WithConstants({4}, 0x34B), "SetChocoboType(\"gold\");");
    Has(WithConstants({1}, 0x34C), "SetSubmarineColor(\"blue\");");
    Has(WithConstants({2}, 0x349), "SetWorldProgress(2); --");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptCallsToTheFunctionsOfAnEntity){
    // The opcodes 0x204 to 0x2FF call a function of the entity of the type that is in the stack.
    Has(WithConstants({3}, 0x205), "CallFunction(3, 1);");
    Has(WithConstants({8}, 0x2FF), "CallFunction(8, 251);");
}

BOOST_AUTO_TEST_CASE(TestWorldScriptConditions){
    const std::string text = Decompile({0x118, 12, 0x110, 0, 0x70, 0x201, 8, 0x306, 0x203});
    BOOST_CHECK(text.find("(Read(12) == 0)") != std::string::npos);
    BOOST_CHECK(text.find("Wait();") != std::string::npos);
    BOOST_CHECK(text.find("goto label_0x208") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestWorldScriptLogicNotOfANotIsTheCondition){
    // not (not x) is x.
    const std::string once = Decompile({0x118, 12, 0x110, 0, 0x70, 0x17, 0x201, 9, 0x306, 0x203});
    BOOST_CHECK(once.find("Read(12) == 0") != std::string::npos);
    const std::string twice = Decompile({0x118, 12, 0x110, 0, 0x70, 0x17, 0x17, 0x201, 10, 0x306, 0x203});
    BOOST_CHECK(twice.find("not not") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(TestWorldScriptAnEmptyEntryOfTheTableIsNoScript){
    WorldEngine engine(1);
    InstVec instructions;
    std::unique_ptr<Disassembler> disassembler = engine.GetDisassembler(instructions);
    disassembler->Open(Script({0x203}, 0));
    disassembler->Disassemble();
    BOOST_CHECK(instructions.empty());
}

BOOST_AUTO_TEST_CASE(TestWorldScriptWithCodeOutsideTheDataIsNoScript){
    std::vector<unsigned char> data = Script({0x203});
    data[6] = 0xFF;   // The pointer of the entry 1.
    data[7] = 0x7F;
    WorldEngine engine(1);
    InstVec instructions;
    std::unique_ptr<Disassembler> disassembler = engine.GetDisassembler(instructions);
    disassembler->Open(std::move(data));
    disassembler->Disassemble();
    BOOST_CHECK(instructions.empty());
}

BOOST_AUTO_TEST_CASE(TestWorldScriptNumberOutsideTheTableIsAnError){
    WorldEngine engine(300);
    InstVec instructions;
    std::unique_ptr<Disassembler> disassembler = engine.GetDisassembler(instructions);
    disassembler->Open(Script({0x203}));
    BOOST_CHECK_THROW(disassembler->Disassemble(), std::out_of_range);
}

BOOST_AUTO_TEST_CASE(TestWorldScriptTruncatedCodeDoesNotCrash){
    const Words code = {0x118, 12, 0x110, 7, 0xE0, 0x306, 0x203};
    const std::vector<unsigned char> full = Script(code);
    for (size_t length = 1024; length <= full.size(); ++ length){
        std::vector<unsigned char> data(full.begin(), full.begin() + length);
        WorldEngine engine(1);
        InstVec instructions;
        std::unique_ptr<Disassembler> disassembler = engine.GetDisassembler(instructions);
        disassembler->Open(std::move(data));
        try{disassembler->Disassemble();}
        catch (const std::exception&){}
    }
}

BOOST_AUTO_TEST_CASE(TestWorldScriptAllTheKernelCalls){
    // Every kernel call of the world scripts, run with the constants 1, 2, 3 and 4 pushed: each takes the last ones it
    // needs from the stack, so the first parameter of a call with 3 is 2.
    struct Call{unsigned opcode; const char* text;};
    const Call calls[] = {
        {0x300, "LoadModel(4); -- Chocobo"},
        {0x302, "SetPlayerEntity();"},
        {0x303, "SetActiveEntityMovespeed(4);"},
        {0x304, "SetActiveEntityDirectionAndFacing(4);"},
        {0x305, "SetWaitFrames(4);"},
        {0x306, "Wait();"},
        {0x307, "SetControlLock(4);"},
        {0x308, "SetActiveEntityMeshCoordinates(3, 4);"},
        {0x309, "SetActiveEntityMeshCoordinatesInMesh(3, 4);"},
        {0x30A, "SetActiveEntitySinkSpeed(4);"},
        {0x30B, "SetActiveEntityHeightOffset(4);"},
        {0x30C, "EnterVehicle();"},
        {0x30D, "UndoActiveEntityMovement();"},
        {0x30E, "PlayAnimation(3, 4);"},
        {0x310, "SetActivePoint(3, 4);"},
        {0x311, "SetLightMeshCoordinates(3, 4);"},
        {0x312, "SetLightMeshCoordinatesInMesh(3, 4);"},
        {0x313, "SetPointAmbientColor(2, 3, 4);"},
        {0x314, "SetPointRadius(3, 4);"},
        {0x315, "SetPointSkyTopColor(2, 3, 4);"},
        {0x316, "SetPointSkyHorizonColor(2, 3, 4);"},
        {0x317, "TriggerBattle(4);"},
        {0x318, "EnterFieldScene(3, 4);"},
        {0x319, "SetCameraView(4);"},
        {0x31B, "kernel_unknown_0x31B();"},
        {0x31C, "SetCameraMode(4);"},
        {0x31F, "SetCameraTurnSpeed(4);"},
        {0x320, "PlaceZolom();"},
        {0x321, "TurnToPoint(4);"},
        {0x324, "SetWindowDimensions(1, 2, 3, 4);"},
        {0x325, "SetWindowMessage(4);"},
        {0x326, "SetWindowPrompt(2, 3, 4);"},
        {0x327, "WaitForPromptAcknowledge();"},
        {0x328, "SetActiveEntityDirection(4);"},
        {0x329, "SetCameraTiltSpeed(4);"},
        {0x32A, "SetCameraZoomSpeed(4);"},
        {0x32B, "SetBattleLock(4);"},
        {0x32C, "SetWindowParameters(3, 4);"},
        {0x32D, "WaitForWindowReady();"},
        {0x32E, "WaitForMessageAcknowledge();"},
        {0x32F, "SetCameraAngle(4);"},
        {0x330, "SetActiveEntity(4);"},
        {0x331, "LeaveVehicle();"},
        {0x332, "RemoveActiveEntity();"},
        {0x333, "FaceEntity(3, 4);"},
        {0x334, "WaitForFunction();"},
        {0x336, "SetActiveEntityMovespeed(4);"},
        {0x339, "DetachActiveEntity();"},
        {0x33A, "SetActiveEntityVerticalSpeed(4);"},
        {0x33B, "FadeOut(3, 4);"},
        {0x33C, "SurfaceSubmarine();"},
        {0x33D, "ReloadWorldMap(4);"},
        {0x33E, "SetWorldMusic(4);"},
        {0x347, "MoveToEntity(4);"},
        {0x348, "FadeIn(3, 4);"},
        {0x349, "SetWorldProgress(4); -- after ultimate weapon killed"},
        {0x34A, "PlayEntityEffect(4);"},
        {0x34B, "SetChocoboType(\"gold\");"},
        {0x34C, "SetSubmarineColor(\"4\");"},
        {0x34D, "StartEntityTrail(2, 3, 4);"},
        {0x34E, "StopEntityTrail(4);"},
        {0x34F, "SetActiveEntityHeight(4);"},
        {0x350, "SetMeteorTexture(4);"},
        {0x351, "SetMusicVolume(4);"},
        {0x352, "SetScreenShake(4);"},
        {0x353, "RestorePlayerPosition();"},
        {0x354, "SetActiveEntityInteractive(4);"},
        {0x355, "SetBattleParameter(4);"},
    };
    for (const Call& call : calls){
        const std::string text = Decompile({0x110, 1, 0x110, 2, 0x110, 3, 0x110, 4, call.opcode, 0x203});
        BOOST_CHECK_MESSAGE(
          text.find(std::string("    ") + call.text) != std::string::npos, std::hex << call.opcode << ": " << call.text
        );
    }
}

namespace{

    // The lines of the script, without the indentation, joined with |.
    std::string Flat(const Words& code){
        std::istringstream in(Decompile(code));
        std::string line, result;
        while (std::getline(in, line)){
            const size_t first = line.find_first_not_of(' ');
            if (first != std::string::npos) result += line.substr(first) + "|";
        }
        return result;
    }

    const std::string HEAD = "System.WorldMap.world_function_1 = function(self)|";

}

BOOST_AUTO_TEST_CASE(TestWorldScriptBranchesAreGotosAndLabels){
    // The world scripts have no structure of if and while in the output: a branch is a goto, which is valid Lua and does
    // the same. The labels are the addresses of the targets.
    BOOST_CHECK_EQUAL(
      Flat({0x118, 12, 0x110, 0, 0x70, 0x201, 8, 0x306, 0x203}),
      HEAD + "if not (Read(12) == 0) then goto label_0x208 end|Wait();|::label_0x208::|do return end|end|"
    );
}

BOOST_AUTO_TEST_CASE(TestWorldScriptIfElse){
    BOOST_CHECK_EQUAL(
      Flat({0x118, 12, 0x110, 0, 0x70, 0x201, 10, 0x306, 0x200, 11, 0x32D, 0x203}),
      HEAD + "if not (Read(12) == 0) then goto label_0x20A end|Wait();|goto label_0x20B|::label_0x20A::|"
      "WaitForWindowReady();|::label_0x20B::|do return end|end|"
    );
}

BOOST_AUTO_TEST_CASE(TestWorldScriptLoopJumpsBackToALabel){
    BOOST_CHECK_EQUAL(
      Flat({0x118, 12, 0x110, 0, 0x70, 0x201, 10, 0x306, 0x200, 0, 0x203}),
      HEAD + "::label_0x200::|if not (Read(12) == 0) then goto label_0x20A end|Wait();|goto label_0x200|"
      "::label_0x20A::|do return end|end|"
    );
}

BOOST_AUTO_TEST_CASE(TestWorldScriptElseIf){
    BOOST_CHECK_EQUAL(
      Flat({0x118, 12, 0x110, 0, 0x70, 0x201, 10, 0x306, 0x200, 21,
            0x118, 13, 0x110, 0, 0x70, 0x201, 20, 0x32D, 0x200, 21, 0x331, 0x203}),
      HEAD + "if not (Read(12) == 0) then goto label_0x20A end|Wait();|goto label_0x215|::label_0x20A::|"
      "if not (Read(13) == 0) then goto label_0x214 end|WaitForWindowReady();|goto label_0x215|::label_0x214::|"
      "LeaveVehicle();|::label_0x215::|do return end|end|"
    );
}

BOOST_AUTO_TEST_CASE(TestWorldScriptNestedConditionsShareTheTarget){
    BOOST_CHECK_EQUAL(
      Flat({0x118, 12, 0x110, 0, 0x70, 0x201, 15, 0x118, 13, 0x110, 1, 0x70, 0x201, 15, 0x306, 0x203}),
      HEAD + "if not (Read(12) == 0) then goto label_0x20F end|if not (Read(13) == 1) then goto label_0x20F end|"
      "Wait();|::label_0x20F::|do return end|end|"
    );
}

BOOST_AUTO_TEST_CASE(TestWorldScriptJumpToTheNextInstructionIsStillALabel){
    BOOST_CHECK_EQUAL(
      Flat({0x200, 3, 0x306, 0x32D, 0x203}),
      HEAD + "goto label_0x203|::label_0x203::|WaitForWindowReady();|do return end|end|"
    );
}

BOOST_AUTO_TEST_CASE(TestWorldScriptConditionWithAnEmptyBody){
    BOOST_CHECK_EQUAL(
      Flat({0x118, 12, 0x110, 0, 0x70, 0x201, 7, 0x203}),
      HEAD + "if not (Read(12) == 0) then goto label_0x207 end|::label_0x207::|do return end|end|"
    );
}
