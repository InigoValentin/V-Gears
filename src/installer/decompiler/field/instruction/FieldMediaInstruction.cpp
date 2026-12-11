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
#include "decompiler/field/instruction/FieldMediaInstruction.h"
#include "decompiler/field/FieldEngine.h"
#include "decompiler/field/FieldCodeGenerator.h"
#include "decompiler/field/FieldDisassembler.h"

void FieldMediaInstruction::ProcessInst(
  Function& func, ValueStack&, Engine* engine, CodeGenerator *code_gen
){
    FunctionMetaData md(func.metadata);
    //std::cout << "Media opcode: " << opcode_ << "\n";
    switch (opcode_){
        case OPCODES::BGMOVIE:
            // The background of the field is a movie: the player walks 1.5 times faster
            // (0x634904), and the scroll goes on while the movie plays (0x643e3c).
            code_gen->AddOutputLine((
              boost::format("entity_manager:set_background_movie(%1%)")
              % FieldCodeGenerator::FormatBool(params_[0]->GetUnsigned())
            ).str());
            break;
        case OPCODES::AKAO2: ProcessAKAO(code_gen); break;
        case OPCODES::MUSIC: ProcessMUSIC(code_gen); break;
        case OPCODES::SOUND: ProcessSOUND(code_gen); break;
        case OPCODES::AKAO: ProcessAKAO(code_gen); break;
        case OPCODES::MUSVT:
            // ff7.exe (0x613a51) plays the track of the field with the AKAO operation 0x14, as
            // CMUSC does with it. junin1a and jundoc1a use it at the end of the parades, and
            // wait (CHMST) for the track to end.
            code_gen->AddOutputLine((
              boost::format("change_map_music(%1%, 0x14, 0)") % params_[0]->GetUnsigned()
            ).str());
            break;
        case OPCODES::MUSVM: code_gen->WriteTodo(md.GetEntityName(), "MUSVM"); break;
        case OPCODES::MULCK: ProcessMULCK(code_gen); break;
        case OPCODES::BMUSC: ProcessBMUSC(code_gen); break;
        case OPCODES::CHMPH: code_gen->WriteTodo(md.GetEntityName(), "CHMPH"); break;
        case OPCODES::PMVIE: ProcessPMVIE(code_gen); break;
        case OPCODES::MOVIE: ProcessMOVIE(code_gen); break;
        case OPCODES::MVIEF: ProcessMVIEF(code_gen); break;
        case OPCODES::FMUSC: code_gen->AddOutputLine((
              boost::format("set_resume_music(%1%)") % params_[0]->GetUnsigned()
            ).str()); break;
        case OPCODES::CMUSC: ProcessCMUSC(code_gen); break;
        case OPCODES::CHMST: ProcessCHMST(code_gen); break;
        default:
            code_gen->AddOutputLine(FieldCodeGenerator::FormatInstructionNotImplemented(
              md.GetEntityName(), address_, opcode_
            ));
    }
}

void FieldMediaInstruction::ProcessBMUSC(CodeGenerator* code_gen){
    // Battle music: one of the music tracks of the field, used by the battles of the field.
    code_gen->AddOutputLine(
      (boost::format("audio_manager:set_battle_track_id(%1%)") % params_[0]->GetUnsigned()).str()
    );
}

void FieldMediaInstruction::ProcessCMUSC(CodeGenerator* code_gen){
    // Changes the music to one of the tracks of the field. The parameters are the track, the banks
    // (always 0), the AKAO operation that ff7.exe runs with the track (0x613b13: 0x14 plays it,
    // 0x18 changes to it with a fade), the time of the fade and three that are always 0.
    code_gen->AddOutputLine((
      boost::format("change_map_music(%1%, %2%, %3%)")
      % params_[0]->GetUnsigned() % params_[2]->GetUnsigned() % params_[3]->GetUnsigned()
    ).str());
}

void FieldMediaInstruction::ProcessCHMST(CodeGenerator* code_gen){
    // Stores in a variable if there is music playing. The first parameter is the bank, in the
    // two nibbles of the first byte, and the second one the address.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned() * 16 + params_[1]->GetUnsigned(),
      params_[2]->GetUnsigned()
    );
    code_gen->AddOutputLine((
      boost::format("%1% = audio_manager:is_music_playing() and 1 or 0") % destination
    ).str());
}

void FieldMediaInstruction::ProcessMUSIC(CodeGenerator* code_gen){
    code_gen->AddOutputLine(
      (boost::format("play_map_music(%1%)") % params_[0]->GetUnsigned()).str()
    );
}

void FieldMediaInstruction::ProcessSOUND(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& soundId = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& panning = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    code_gen->AddOutputLine((
      boost::format("field_sounds(%1%, %2%)") % panning % soundId
    ).str());
}

bool FieldMediaInstruction::IsIgnoredAkao(const int op){
    // The operations that ff7.exe doesn't do anything with (the table at 0x737781).
    return (op >= 0x11 && op <= 0x13) || op == 0x16 || op == 0x17 || (op >= 0x1A && op <= 0x1F)
      || (op >= 0x2C && op <= 0x2F) || (op >= 0x31 && op <= 0x97) || op == 0x9E || op == 0x9F
      || op == 0xBE || op == 0xBF || (op >= 0xC3 && op <= 0xCF) || (op >= 0xD3 && op <= 0xEF);
}

void FieldMediaInstruction::ProcessAKAO(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& param1 = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[7]->GetUnsigned()
    );
    const auto& param2 = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[8]->GetUnsigned()
    );
    const auto& param3 = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[2]->GetUnsigned(), params_[9]->GetUnsigned()
    );
    const auto& param4 = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[3]->GetUnsigned(), params_[10]->GetUnsigned()
    );
    const auto& param5 = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[5]->GetUnsigned(), params_[11]->GetUnsigned()
    );
    int op = static_cast<int>(params_[6]->GetUnsigned());
    const std::string signed1 = "signed_byte(" + param1 + ")";
    switch (op){
        /*code_gen->AddOutputLine((
            boost::format("-- music:execute_akao(0x%6$02x, %1%, %2%, %3%, %4%, %5%)")
            % param1 % param2 % param3 % param4 % param5 % op
        ).str());*/
        case 0x10: // Play music.
        case 0x14: // Play music.
            code_gen->AddOutputLine(
              (boost::format("audio_manager:play_music(\"%1%\")") % param1).str()
            );
            break;
        case 0x18: // Resume music.
        case 0x19: // Resume music.
            code_gen->AddOutputLine(
              (boost::format("audio_manager:play_music(\"%1%\")") % param1).str()
            );
            break;
        // The sounds: the first operand is the side they come from, then come the sounds.
        case 0x20:
        case 0x24:
            code_gen->AddOutputLine((
              boost::format("field_sounds(%1%, %2%)") % param1 % param2
            ).str());
            break;
        case 0x21:
        case 0x25:
            code_gen->AddOutputLine((
              boost::format("field_sounds(%1%, %2%, %3%)") % param1 % param2 % param3
            ).str());
            break;
        case 0x22:
        case 0x26:
            code_gen->AddOutputLine((
              boost::format("field_sounds(%1%, %2%, %3%, %4%)") % param1 % param2 % param3 % param4
            ).str());
            break;
        case 0x23:
        case 0x27:
            code_gen->AddOutputLine((
              boost::format("field_sounds(%1%, %2%, %3%, %4%, %5%)") % param1 % param2 % param3 % param4 % param5
            ).str());
            break;
        case 0x28: // One sound in the channel 1, 2, 3 or 4.
        case 0x29:
        case 0x2A:
        case 0x2B:
            code_gen->AddOutputLine((
              boost::format("field_sound(%1%, %2%, %3%)") % (op - 0x27) % param1 % param2
            ).str());
            break;
        case 0x30: // A sound in the channel 5, in the center.
            code_gen->AddOutputLine((
              boost::format("field_sound(5, 64, %1%)") % param1
            ).str());
            break;
        case 0xA0:
        case 0xA1:
        case 0xA2:
        case 0xA3:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_volume(%1%, %2%, 0)") % (op - 0x9F) % param1
            ).str());
            break;
        case 0xA4: // Over some time, in sixtieths of a second.
        case 0xA5:
        case 0xA6:
        case 0xA7:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_volume(%1%, %2%, (%3%) / 60)") % (op - 0xA3) % param2 % param1
            ).str());
            break;
        case 0xA8:
        case 0xA9:
        case 0xAA:
        case 0xAB:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pan(%1%, %2%, 0)") % (op - 0xA7) % param1
            ).str());
            break;
        case 0xAC: // Over some time, in sixtieths of a second.
        case 0xAD:
        case 0xAE:
        case 0xAF:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pan(%1%, %2%, (%3%) / 60)") % (op - 0xAB) % param2 % param1
            ).str());
            break;
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pitch(%1%, %2%, 0)") % (op - 0xAF) % signed1
            ).str());
            break;
        case 0xB4: // Over some time, in sixtieths of a second.
        case 0xB5:
        case 0xB6:
        case 0xB7:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pitch(%1%, %2%, (%3%) / 60)") % (op - 0xB3) % param2 % param1
            ).str());
            break;
        case 0xB8: // All the channels.
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_volume(0, %1%, 0)") % param1
            ).str());
            break;
        case 0xB9:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_volume(0, %1%, (%2%) / 60)") % param2 % param1
            ).str());
            break;
        case 0xBA: // All the channels.
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pan(0, %1%, 0)") % param1
            ).str());
            break;
        case 0xBB:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pan(0, %1%, (%2%) / 60)") % param2 % param1
            ).str());
            break;
        case 0xBC: // All the channels.
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pitch(0, %1%, 0)") % signed1
            ).str());
            break;
        case 0xBD:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_channel_pitch(0, %1%, (%2%) / 60)") % param2 % param1
            ).str());
            break;
        case 0xC0: // Volume of the music.
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_track_volume(%1%, 0)") % param1
            ).str());
            break;
        case 0xC1:
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_track_volume(%1%, (%2%) / 60)") % param2 % param1
            ).str());
            break;
        case 0xC2: // From a volume to another one.
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_track_volume(%1%, 0)") % param2
            ).str());
            code_gen->AddOutputLine((
              boost::format("audio_manager:set_track_volume(%1%, (%2%) / 60)") % param3 % param1
            ).str());
            break;
        case 0xF0:
            code_gen->AddOutputLine("audio_manager:stop_music()");
            break;
        case 0xF1:
            code_gen->AddOutputLine("audio_manager:stop_sounds()");
            break;
        default:
            if (IsIgnoredAkao(op)){
                code_gen->AddOutputLine((
                  boost::format("-- AKAO 0x%1$02x does nothing in the PC version.") % op
                ).str());
                break;
            }
            code_gen->AddOutputLine((
                boost::format("-- Unknown akao operation AKAO(0x%6$02x, %1%, %2%, %3%, %4%, %5%)")
                % param1 % param2 % param3 % param4 % param5 % op
            ).str());
    }
}

void FieldMediaInstruction::ProcessMULCK(CodeGenerator* code_gen){
    code_gen->AddOutputLine((
      boost::format("music_lock(%1%)")
      % FieldCodeGenerator::FormatBool(params_[0]->GetUnsigned())
    ).str());
}

namespace{

    // The movies, in the order the game identifies them. It's the list in FF7.EXE.
    const char* const MOVIES[] = {
      "fship2",
      "fship2n",
      "d_ropego",
      "d_ropein",
      "u_ropein",
      "u_ropego",
      "gold2",
      "gold3",
      "gold4",
      "gold6",
      "gold5",
      "boogup",
      "boogdown",
      "junair_u",
      "junair_d",
      "junelein",
      "junelego",
      "junin_in",
      "junin_go",
      "moriya",
      "mkup",
      "northmk",
      "mk8",
      "ontrain",
      "mainplr",
      "smk",
      "southmk",
      "plrexp",
      "fallpl",
      "monitor",
      "bike",
      "mtnvl",
      "mtnvl2",
      "brgnvl",
      "nvlmk",
      "nivlsfs",
      "jenova_e",
      "junon",
      "hiwind0",
      "mtcrl",
      "gold1",
      "biskdead",
      "boogdemo",
      "boogstar",
      "setogake",
      "rcktfail",
      "jairofly",
      "jairofal",
      "gold7",
      "gold7_2",
      "earithdd",
      "funeral",
      "car_1209",
      "opening",
      "greatpit",
      "c_scene1",
      "c_scene2",
      "c_scene3",
      "biglight",
      "meteosky",
      "weapon0",
      "weapon1",
      "weapon2",
      "weapon3",
      "weapon4",
      "weapon5",
      "hwindfly",
      "phoenix",
      "nrcrl",
      "nrcrl_b",
      "dumcrush",
      "zmind01",
      "zmind02",
      "zmind03",
      "gelnica",
      "rcketoff",
      "white2"
    };
}

void FieldMediaInstruction::ProcessPMVIE(CodeGenerator* code_gen){
    const size_t id = params_[0]->GetUnsigned();
    if (id >= sizeof(MOVIES) / sizeof(MOVIES[0])){
        code_gen->AddOutputLine(
          (boost::format("-- Unknown movie %1%") % id).str()
        );
        return;
    }
    // The scale of the field, to place the models over the movie.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("movie_player:set(\"%1%\", %2%)") % MOVIES[id] % cg->GetScaleFactor()
    ).str());
}

void FieldMediaInstruction::ProcessMOVIE(CodeGenerator* code_gen){
    code_gen->AddOutputLine("movie_player:play()");
}

void FieldMediaInstruction::ProcessMVIEF(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[2]->GetUnsigned());
    code_gen->AddOutputLine(
      (boost::format("%1% = movie_player:get_frame()") % destination).str()
    );
}
