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
#include <stdexcept>
#include <boost/format.hpp>
#include "decompiler/field/instruction/FieldWindowInstruction.h"
#include "decompiler/field/FieldEngine.h"
#include "decompiler/field/FieldCodeGenerator.h"
#include "decompiler/field/FieldDisassembler.h"
#include "extractors/TutorialConverter.h"

static bool TryParseInteger(const std::string& value, int& parsed_value){
  size_t parsed_length = 0;
  try{
    parsed_value = std::stoi(value, &parsed_length);
    return parsed_length == value.size();
  }
  catch (const std::invalid_argument&){
    return false;
  }
  catch (const std::out_of_range&){
    return false;
  }
}

void FieldWindowInstruction::ProcessMPARA(CodeGenerator* code_gen){
    // Gives a value to a variable code of the dialogs of a window. The parameters are the bank
    // (in the two nibbles of the first byte), the window, the number of the variable code in the
    // text and the value, or its address if the bank is not zero.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const uint32 bank = params_[0]->GetUnsigned() * 16 + params_[1]->GetUnsigned();
    const auto& value = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), bank, params_[4]->GetUnsigned()
    );
    code_gen->AddOutputLine((
      boost::format("dialog:set_variable(\"%1%\", \"var%2%\", tostring(%3%))")
      % params_[2]->GetUnsigned() % params_[3]->GetUnsigned() % value
    ).str());
}

void FieldWindowInstruction::ProcessInst(
  Function& func, ValueStack&, Engine* engine, CodeGenerator *code_gen
){
    FieldEngine& eng = static_cast<FieldEngine&>(*engine);
    FunctionMetaData md(func.metadata);
    //std::cout << "Window opcode: " << opcode_ << "\n";
    switch (opcode_){
        case OPCODES::TUTOR: ProcessTUTOR(code_gen, eng.GetScriptName()); break;
        case OPCODES::WCLS: ProcessWCLSE(code_gen); break;
        case OPCODES::WSIZW: ProcessWSIZW(code_gen); break;
        case OPCODES::WSPCL: ProcessWSPCL(code_gen); break;
        case OPCODES::WNUMB: ProcessWNUMB(code_gen); break;
        case OPCODES::STTIM: ProcessSTTIM(code_gen); break;
        case OPCODES::MESSAGE: ProcessMESSAGE(code_gen, eng.GetScriptName()); break;
        case OPCODES::MPARA: ProcessMPARA(code_gen); break;
        case OPCODES::MPRA2: ProcessMPARA(code_gen); break;
        case OPCODES::MPNAM: ProcessMPNAM(code_gen, eng.GetScriptName()); break;
        case OPCODES::ASK: ProcessASK(code_gen, eng.GetScriptName()); break;
        case OPCODES::MENU: ProcessMENU(code_gen); break;
        case OPCODES::MENU2: ProcessMENU2(code_gen); break;
        case OPCODES::WINDOW: ProcessWINDOW(code_gen); break;
        case OPCODES::WMOVE: ProcessWMOVE(code_gen); break;
        case OPCODES::WMODE: ProcessWMODE(code_gen); break;
        case OPCODES::WREST: ProcessWREST(code_gen); break;
        case OPCODES::WCLSE: ProcessWCLSE(code_gen); break;
        case OPCODES::WROW: code_gen->WriteTodo(md.GetEntityName(), "WROW"); break;
        case OPCODES::GWCOL: code_gen->WriteTodo(md.GetEntityName(), "GWCOL"); break;
        case OPCODES::SWCOL: ProcessSWCOL(code_gen); break;
        default:
            code_gen->AddOutputLine(FieldCodeGenerator::FormatInstructionNotImplemented(
              md.GetEntityName(), address_, opcode_
            ));
    }
}

void FieldWindowInstruction::ProcessWMOVE(CodeGenerator* code_gen){
    // Operands: the window and the signed distances to move it.
    code_gen->AddOutputLine((
      boost::format("dialog:dialog_move(\"%1%\", %2%, %3%)")
      % params_[0]->GetUnsigned() % params_[1]->GetSigned() % params_[2]->GetSigned()
    ).str());
}

void FieldWindowInstruction::ProcessWREST(CodeGenerator* code_gen){
    code_gen->AddOutputLine(
      (boost::format("dialog:dialog_reset(\"%1%\")") % params_[0]->GetUnsigned()).str()
    );
}

void FieldWindowInstruction::ProcessSWCOL(CodeGenerator* code_gen){
    // Operands: the banks of the corner and of the three channels, and their values.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("set_window_colour(%1%, %2%, %3%, %4%)")
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned(), params_[4]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned(), params_[5]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[2]->GetUnsigned(), params_[6]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[3]->GetUnsigned(), params_[7]->GetUnsigned()
      )
    ).str());
}

void FieldWindowInstruction::ProcessWSIZW(CodeGenerator* code_gen){
    // Do the same as window.
    auto windowId = params_[0]->GetUnsigned();
    auto x = params_[1]->GetUnsigned();
    auto y = params_[2]->GetUnsigned();
    auto width = params_[3]->GetUnsigned();
    auto height = params_[4]->GetUnsigned();
    code_gen->AddOutputLine((
      boost::format("dialog:dialog_open(\"%1%\", %2%, %3%, %4%, %5%) -- WSIZW")
      % windowId % x % y % width % height
    ).str());
}

void FieldWindowInstruction::ProcessWNUMB(CodeGenerator* code_gen){
    // Operands: the bank of the value (two nibbles), the window, the address of the value (a word
    // of the bank) and the number of digits, with a byte that is zero between them.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const std::string value = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    code_gen->AddOutputLine((
      boost::format("dialog:set_number(\"%1%\", %2%, %3%)")
      % params_[2]->GetUnsigned() % value % params_[5]->GetUnsigned()
    ).str());
}

void FieldWindowInstruction::ProcessWSPCL(CodeGenerator* code_gen){
    auto window_id = params_[0]->GetUnsigned();
    std::string numeric = "false";
    std::string timer = "false";
    if (params_[1]->GetUnsigned() == 1){
        numeric = "true";
        timer = "true";
    }
    else if (params_[1]->GetUnsigned() == 2){
        numeric = "true";
        timer = "false";
    }
    code_gen->AddOutputLine((
      boost::format("dialog:set_numeric(\"%1%\", %2%, %3%) -- x: %4%,  y: %5%")
      % window_id % numeric % timer % params_[2]->GetUnsigned() % params_[3]->GetUnsigned()
    ).str());
}

void FieldWindowInstruction::ProcessWMODE(CodeGenerator* code_gen){
    auto window_id = params_[0]->GetUnsigned();
    std::string closeable = "true";
    if (params_[2]->GetUnsigned() == 1) closeable = "false";
    code_gen->AddOutputLine((
      boost::format("dialog:set_mode(\"%1%\", %2%, %3%)")
      % window_id % params_[1]->GetUnsigned() % closeable
    ).str());
}

void FieldWindowInstruction::ProcessWINDOW(CodeGenerator* code_gen){
    // Initializes a new window. It won't be displayed until MESSAGE is used.
    auto windowId = params_[0]->GetUnsigned();
    auto x = params_[1]->GetUnsigned();
    auto y = params_[2]->GetUnsigned();
    auto width = params_[3]->GetUnsigned();
    auto height = params_[4]->GetUnsigned();
    code_gen->AddOutputLine((
      boost::format("dialog:dialog_open(\"%1%\", %2%, %3%, %4%, %5%)")
      % windowId % x % y % width % height
    ).str());
}

void FieldWindowInstruction::ProcessMENU(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const std::string menu_id_value = FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned(), params_[2]->GetSigned(),
        FieldCodeGenerator::ValueType::Integer
      );
    const std::string param_value = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetSigned(),
      FieldCodeGenerator::ValueType::Integer
    );
    int menu_id = 0;
    int param = 0;
    if (!TryParseInteger(menu_id_value, menu_id) || !TryParseInteger(param_value, param)){
        code_gen->AddOutputLine(
          "dispatch_menu(" + menu_id_value + ", " + param_value + ")"
        );
        return;
    }
    switch(menu_id){
        case 0x05: // Ending credits.
            code_gen->AddOutputLine("ending_credits()");
            break;
        case 0x06: // Name menu
            if (param >= 100) // From 100 on, it names a chocobo.
                code_gen->AddOutputLine("name_chocobo()");
            else
                code_gen->AddOutputLine((boost::format("name_character(%1%)") % param).str());
            break;
        case 0x07: // Form party.
            // Parameters other than zero ask for a party of that size (1 to 3), or for one of the
            // teams of the last dungeon (4 to 8).
            if (param == 0) code_gen->AddOutputLine("Party.choose_party()");
            else code_gen->AddOutputLine((boost::format("Party.choose_party(%1%)") % param).str());
            break;
        case 0x08: //Shop
            code_gen->AddOutputLine((boost::format("open_shop(%1%)") % param).str());
            break;
        case 0x09: // Party menu
            code_gen->AddOutputLine("open_menu(\"party\")");
            break;
        case 0x0E: // Party menu
            code_gen->AddOutputLine("open_menu(\"save\")");
            break;
        case 0x0F: // Steal materia event.
            code_gen->AddOutputLine("Party.steal_materia()");
            break;
        case 0x10: // The stolen materia are returned.
            code_gen->AddOutputLine("Party.return_stolen_materia()");
            break;
        case 0x16: // Check if a special materia can be made.
            code_gen->AddOutputLine(
              (boost::format("Party.check_special_materia(%1%)") % param).str()
            );
            break;
        case 0x17: // Make a special materia.
            code_gen->AddOutputLine(
              (boost::format("Party.make_special_materia(%1%)") % param).str()
            );
            break;
        case 0x18: // Record the levels of the characters.
            code_gen->AddOutputLine("Party.record_levels()");
            break;
        case 0x11: // Take the materia off a character.
            code_gen->AddOutputLine(
              (boost::format("Characters.unequip_materia(%1%)") % param).str()
            );
            break;
        case 0x12: // Remove materia from character.
            code_gen->AddOutputLine(
              (boost::format("Characters.remove_materia(%1%)") % param).str()
            );
            break;
        case 0x13: // Restore character materia.
            code_gen->AddOutputLine(
              (boost::format("Characters.restore_materia(%1%)") % param).str()
            );
            break;
        case 0x19: // Used before the last battle.
            // ff7.exe leaves the field for a mode that does nothing, and comes back.
            code_gen->AddOutputLine("-- MENU 25: nothing to do.");
            break;
        default:
            code_gen->AddOutputLine(
              (boost::format("-- Unknown menu %1% (%2%)") % menu_id % param).str()
            );
    }
}

void FieldWindowInstruction::ProcessSTTIM(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const std::string hours = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[4]->GetSigned(),
      FieldCodeGenerator::ValueType::Integer
    );
    const std::string minutes = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[5]->GetSigned(),
      FieldCodeGenerator::ValueType::Integer
    );
    const std::string seconds = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[3]->GetUnsigned(), params_[6]->GetSigned(),
      FieldCodeGenerator::ValueType::Integer
    );
    code_gen->AddOutputLine(
      "Timer.set(3600 * (" + hours + ") + 60 * (" + minutes + ") + (" + seconds + "))"
    );
}

void FieldWindowInstruction::ProcessMESSAGE(
  CodeGenerator* code_gen, const std::string& script_name
){
    // Displays a dialog in the WINDOW that has previously been initialized to display this dialog.
    auto window_id = params_[0]->GetUnsigned();
    auto dialog_id = params_[1]->GetUnsigned();
    // The engine needs a position and size to show a message. Some fields show messages in
    // windows that are never defined, so these get default ones.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    if (!cg->IsWindowDefined(window_id)){
        code_gen->AddOutputLine((
          boost::format("dialog:dialog_open(\"%1%\", %2%, %3%, %4%, %5%) -- Default, no WINDOW")
          % window_id % FieldCodeGenerator::DEFAULT_WINDOW_X % FieldCodeGenerator::DEFAULT_WINDOW_Y
          % FieldCodeGenerator::DEFAULT_WINDOW_WIDTH % FieldCodeGenerator::DEFAULT_WINDOW_HEIGHT
        ).str());
    }
    code_gen->AddOutputLine((
      boost::format("dialog:dialog_set_text(\"%1%\", \"%2%_%3%\")")
      % window_id % script_name % dialog_id
    ).str());
    code_gen->AddOutputLine(
      (boost::format("dialog:dialog_wait_for_close(\"%1%\")") % window_id).str()
    );
}

void FieldWindowInstruction::ProcessASK(CodeGenerator* code_gen, const std::string& script_name){
    auto bank = params_[0]->GetUnsigned() + params_[1]->GetUnsigned();
    auto window_id = params_[2]->GetUnsigned();
    auto dialog_id = params_[3]->GetUnsigned();
    auto first = params_[4]->GetUnsigned();
    auto last = params_[5]->GetUnsigned();
    auto address = params_[6]->GetUnsigned();
    code_gen->AddOutputLine((
      boost::format("dialog_ask(\"%1%\", \"%2%_%3%\", %4%, %5%, %6%, %7%)")
      % window_id % script_name % dialog_id % first % last % bank % address
    ).str());
    //code_gen->AddOutputLine(
    //  (boost::format("dialog:ask_wait_for_close(\"%1%\")") % window_id).str()
    //);
}

void FieldWindowInstruction::ProcessTUTOR(CodeGenerator* code_gen, const std::string& field_name){
    const std::string file = TutorialConverter::FileOfField(field_name);
    if (file.empty()){
        code_gen->WriteTodo(field_name, "TUTOR");
        return;
    }
    // The tutorials of a file are numbered from 1 by the opcode as well (ff7.exe subtracts 1).
    code_gen->AddOutputLine(
      (boost::format("tutorial(\"%1%\", %2%)") % file % params_[0]->GetUnsigned()).str()
    );
}

void FieldWindowInstruction::ProcessWCLSE(CodeGenerator* code_gen){
    // Close a dialog.
    auto windowId = params_[0]->GetUnsigned();
    code_gen->AddOutputLine((boost::format("dialog:dialog_close(\"%1%\")") % windowId).str());
}

void FieldWindowInstruction::ProcessMPNAM(CodeGenerator* code_gen, const std::string& script_name){
    code_gen->AddOutputLine((
      boost::format("set_map_name(\"%1%_%2%\")") % script_name % params_[0]->GetUnsigned()
    ).str());
}

void FieldWindowInstruction::ProcessMENU2(CodeGenerator* code_gen){
    code_gen->AddOutputLine((
      boost::format("menu_lock(%1%)")
      % FieldCodeGenerator::FormatBool(params_[0]->GetUnsigned())
    ).str());
}
