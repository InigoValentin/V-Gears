/*
 * V-Gears
 * Copyright (C) 2022 V-Gears Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <iostream>
#include <sstream>
#include <boost/format.hpp>
#include "decompiler/field/instruction/FieldModuleInstruction.h"
#include "decompiler/field/FieldEngine.h"
#include "decompiler/field/FieldCodeGenerator.h"
#include "decompiler/field/FieldDisassembler.h"

void FieldModuleInstruction::ProcessInst(
  Function& func, ValueStack&, Engine* engine, CodeGenerator *code_gen
){
    FunctionMetaData md(func.metadata);
    //std::cout << "Module opcode: " << opcode_ << "\n";
    switch (opcode_){
        case OPCODES::DSKCG:
            // There are no disks to change, but the game remembers which one is in: a few movies are different in
            // each one.
            code_gen->AddOutputLine((boost::format("set_disk(%1%)") % params_[0]->GetUnsigned()).str());
            break;
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::ARROW:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::PNAME:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::GMSPD:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::SMSPD:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::FLMAT:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::FLITM:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::BTLCK:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::MVLCK:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::SPCNM:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::RSGLB:
        case (OPCODES::SPECIAL << 8) | OPCODES_SPECIAL::CLITM:
            ProcessSPECIAL(code_gen, md.GetEntityName(), static_cast<FieldEngine*>(engine));
            break;
        case OPCODES::MINIGAME: ProcessMINIGAME(code_gen, func); break;
        case OPCODES::BTMD2: ProcessBTMD2(code_gen); break;
        case OPCODES::BTRLD: ProcessBTRLD(code_gen); break;
        case OPCODES::BTLTB: ProcessBTLTB(code_gen); break;
        case OPCODES::MAPJUMP: ProcessMAPJUMP(code_gen, func); break;
        case OPCODES::LSTMP: ProcessLSTMP(code_gen); break;
        case OPCODES::BATTLE: ProcessBATTLE(code_gen); break;
        case OPCODES::BTLON: ProcessBTLON(code_gen); break;
        case OPCODES::BTLMD: ProcessBTLMD(code_gen); break;
        case OPCODES::MPJPO:
            // Gateway function will do nothing if this is set to true
            code_gen->AddOutputLine(
              std::string("Data.DisableGateways=")
              + (params_[0]->GetUnsigned() ? "true" : "false")
            );
            break;
        // Prepare to change map, don't need to output anything for this.
        case OPCODES::PMJMP: code_gen->AddOutputLine("-- Prepare map change"); break;
        // Prepare to change map, don't need to output anything for this,
        // seems to be the same thing as PMJMP.
        case OPCODES::PMJMP2: code_gen->AddOutputLine("-- Prepare map change 2"); break;
        case OPCODES::GAMEOVER: code_gen->AddOutputLine("game_over()"); break;
        default:
            code_gen->AddOutputLine(FieldCodeGenerator::FormatInstructionNotImplemented(
              md.GetEntityName(), address_, opcode_
            ));
    }
}

void FieldModuleInstruction::ProcessSPECIAL(
  CodeGenerator* code_gen, const std::string& entity, const FieldEngine* engine
){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    switch (opcode_ & 0xFF){
        case OPCODES_SPECIAL::ARROW:
            // It hides (1) or shows (0) the pointer over the player.
            code_gen->AddOutputLine((
              boost::format("entity_manager:set_field_pointer(%1%)")
              % (params_[0]->GetUnsigned() == 0 ? "true" : "false")
            ).str());
            break;
        case OPCODES_SPECIAL::PNAME:
            // Copies the name of a character to the variables. No field uses it.
            code_gen->WriteTodo(entity, "PNAME");
            break;
        case OPCODES_SPECIAL::GMSPD:
            // Operands: the bank, in the low nibble, and the address where the speed is stored.
            code_gen->AddOutputLine((
              boost::format("%1% = get_field_message_speed()")
              % FieldCodeGenerator::FormatValueOrVariable(
                cg->GetFormatter(), params_[0]->GetUnsigned() & 0xF, params_[1]->GetUnsigned()
              )
            ).str());
            break;
        case OPCODES_SPECIAL::SMSPD:
            // Operands: the bank, in the low nibble, and the speed or the address to read it from.
            code_gen->AddOutputLine((
              boost::format("set_field_message_speed(%1%)")
              % FieldCodeGenerator::FormatValueOrVariable(
                cg->GetFormatter(), params_[0]->GetUnsigned() & 0xF, params_[1]->GetUnsigned()
              )
            ).str());
            break;
        case OPCODES_SPECIAL::FLMAT: code_gen->AddOutputLine("fill_materia()"); break;
        case OPCODES_SPECIAL::FLITM: code_gen->AddOutputLine("fill_items()"); break;
        case OPCODES_SPECIAL::BTLCK:
            code_gen->AddOutputLine((
              boost::format("Battle.set_lock(%1%)")
              % FieldCodeGenerator::FormatBool(params_[0]->GetUnsigned())
            ).str());
            break;
        case OPCODES_SPECIAL::MVLCK:
            code_gen->AddOutputLine((
              boost::format("movie_player:set_lock(%1%)")
              % FieldCodeGenerator::FormatBool(params_[0]->GetUnsigned())
            ).str());
            break;
        case OPCODES_SPECIAL::SPCNM:
            // Operands: the character and the text of the field that is its new name.
            if (engine == nullptr) break;
            code_gen->AddOutputLine((
              boost::format("set_character_name(%1%, \"%2%_%3%\")")
              % params_[0]->GetUnsigned() % engine->GetScriptName() % params_[1]->GetUnsigned()
            ).str());
            break;
        case OPCODES_SPECIAL::RSGLB: code_gen->AddOutputLine("reset_game_variables()"); break;
        case OPCODES_SPECIAL::CLITM: code_gen->AddOutputLine("clear_items()"); break;
    }
}

void FieldModuleInstruction::ProcessLSTMP(CodeGenerator* code_gen){
    // Stores the ID of the field the player comes from (see the header of the scripts).
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // Bank 0 is not a variable (some fields use it with no destination): nothing to store.
    if (params_[0]->GetUnsigned() * 16 + params_[1]->GetUnsigned() == 0){
        code_gen->AddOutputLine("-- LSTMP without a destination");
        return;
    }
    code_gen->AddOutputLine((
      boost::format("%1% = Data.PreviousFieldId or 0")
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned() * 16 + params_[1]->GetUnsigned(),
        params_[2]->GetUnsigned()
      )
    ).str());
}

void FieldModuleInstruction::ProcessBATTLE(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // Operands: two bank nibbles, one of them always zero, and then the battle ID or the address
    // to read it from.
    const auto& battle_id = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned() + params_[1]->GetUnsigned(),
      params_[2]->GetUnsigned()
    );
    code_gen->AddOutputLine((boost::format("Battle.start(%1%)") % battle_id).str());
}

void FieldModuleInstruction::ProcessBTLMD(CodeGenerator* code_gen){
    // Battle mode: flags for the next battles, see BattleManager::ScriptSetMode.
    code_gen->AddOutputLine(
      (boost::format("battle_manager:set_mode(%1%)") % params_[0]->GetUnsigned()).str()
    );
}

void FieldModuleInstruction::ProcessBTLON(CodeGenerator* code_gen){
    code_gen->AddOutputLine((
      boost::format("entity_manager:random_encounters_on(%1%)")
      % FieldCodeGenerator::FormatInvertedBool(params_[0]->GetUnsigned())
    ).str());
}

void FieldModuleInstruction::ProcessBTMD2(CodeGenerator* code_gen){
    // Battle mode, as BTLMD with more flags. The first byte has the flags of BTLMD, the lowest
    // bit of the second one skips the victory pose, and the third one, if it isn't 0, prevents
    // the game over. The engine takes the last two as bits 0x200 and 0x100.
    const unsigned int value = params_[0]->GetUnsigned();
    unsigned int mode = value & 0xFF;
    if ((value & 0x100) != 0) mode |= 0x200;
    if ((value & 0xFF0000) != 0) mode |= 0x100;
    code_gen->AddOutputLine((boost::format("battle_manager:set_mode(%1%)") % mode).str());
}

void FieldModuleInstruction::ProcessBTRLD(CodeGenerator* code_gen){
    // Operands: the bank, in the low nibble, and the address where the result of the last battle
    // is stored.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("%1% = Battle.result")
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned(), params_[2]->GetUnsigned()
      )
    ).str());
}

void FieldModuleInstruction::ProcessBTLTB(CodeGenerator* code_gen){
    // Random encounter table of the field: 0 is the first one, any other value the second one.
    code_gen->AddOutputLine((
      boost::format("entity_manager:set_encounter_table(%1%)")
      % (params_[0]->GetUnsigned() == 0 ? 1 : 2)
    ).str());
}

void FieldModuleInstruction::ProcessMINIGAME(CodeGenerator* code_gen, Function& func){
    // Operands: the field where the game goes on when the minigame ends (and where the player is
    // placed there, as in MAPJUMP) and the number of the minigame.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto target_map_id = params_[0]->GetUnsigned();
    FunctionMetaData md(func.metadata);
    const std::string source_spawn_point_name = cg->GetFormatter().GetSpawnPointName(
      target_map_id, md.GetEntityName(), func.name, address_
    );
    cg->GetFormatter().AddSpawnPoint(
      target_map_id, md.GetEntityName(), func.name, address_,
      params_[1]->GetSigned(), // X
      params_[2]->GetSigned(), // Y
      params_[3]->GetSigned(), // Walk mesh triangle ID
      params_[4]->GetSigned()  // Angle
    );
    const std::string target_map_name = cg->GetFormatter().GetMapName(target_map_id);
    code_gen->AddOutputLine((
      boost::format("minigame(%1%, \"%2%\", \"%3%\")")
      % params_[5]->GetUnsigned() % target_map_name % source_spawn_point_name
    ).str());
}

void FieldModuleInstruction::ProcessMAPJUMP(CodeGenerator* code_gen, Function& func){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto target_map_id = params_[0]->GetUnsigned();
    FunctionMetaData md(func.metadata);
    const std::string source_spawn_point_name = cg->GetFormatter().GetSpawnPointName(
      target_map_id, md.GetEntityName(), func.name, address_
    );
    cg->GetFormatter().AddSpawnPoint(
      target_map_id, md.GetEntityName(), func.name, address_,
      params_[1]->GetSigned(), // X
      params_[2]->GetSigned(), // Y
      params_[3]->GetSigned(), // Walk mesh triangle ID
      params_[4]->GetSigned()  // Angle
    );
    const std::string target_map_name = cg->GetFormatter().GetMapName(target_map_id);
    code_gen->AddOutputLine(
      "load_field_map_request(\"" + target_map_name + "\", \"" + source_spawn_point_name + "\")"
    );
    // The field is left at once in the original game, so the script that jumps does not go on. Here the scripts keep
    // running while the screen fades out, and a script that loops (the one that counts the exits of the desert of
    // Corel) would do its steps again in every frame.
    code_gen->AddOutputLine("while true do script:wait(1) end");
}
