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

#include <cstdint>
#include <iostream>
#include <sstream>
#include <boost/format.hpp>
#include "decompiler/field/instruction/FieldBackgroundInstruction.h"
#include "decompiler/field/FieldEngine.h"
#include "decompiler/field/FieldCodeGenerator.h"
#include "decompiler/field/FieldDisassembler.h"

void FieldBackgroundInstruction::ProcessInst(
  Function& func, ValueStack&, Engine* engine, CodeGenerator *code_gen
){
    FunctionMetaData md(func.metadata);
    //std::cout << "Background opcode: " << opcode_ << "\n";
    switch (opcode_){
        case OPCODES::BGPDH: ProcessBGPDH(code_gen); break;
        case OPCODES::BGSCR: ProcessBGSCR(code_gen); break;
        case OPCODES::MPPAL: ProcessMPPAL(code_gen); break;
        case OPCODES::BGON: ProcessBGON(code_gen, static_cast<FieldEngine&>(*engine)); break;
        case OPCODES::BGOFF: ProcessBGOFF(code_gen, static_cast<FieldEngine&>(*engine)); break;
        case OPCODES::BGROL: ProcessBGROL(code_gen, static_cast<FieldEngine&>(*engine), 1); break;
        case OPCODES::BGROL2: ProcessBGROL(code_gen, static_cast<FieldEngine&>(*engine), -1); break;
        case OPCODES::BGCLR: ProcessBGCLR(code_gen, static_cast<FieldEngine&>(*engine)); break;
        case OPCODES::STPAL: ProcessSTPAL(code_gen); break;
        case OPCODES::LDPAL: ProcessLDPAL(code_gen, static_cast<FieldEngine&>(*engine)); break;
        case OPCODES::CPPAL: ProcessCPPAL(code_gen); break;
        case OPCODES::RTPAL: ProcessRTPAL(code_gen); break;
        case OPCODES::ADPAL: ProcessADPAL(code_gen); break;
        case OPCODES::MPPAL2: ProcessMPPAL2(code_gen); break;
        case OPCODES::STPLS: ProcessSTPLS(code_gen); break;
        case OPCODES::LDPLS: ProcessLDPLS(code_gen); break;
        case OPCODES::CPPAL2: ProcessCPPAL2(code_gen); break;
        case OPCODES::ADPAL2: ProcessADPAL2(code_gen); break;
        case OPCODES::RTPAL2: code_gen->WriteTodo(md.GetEntityName(), "RTPAL2"); break;
        default:
            code_gen->AddOutputLine(FieldCodeGenerator::FormatInstructionNotImplemented(
              md.GetEntityName(), address_, opcode_
            ));
    }
}

void FieldBackgroundInstruction::ProcessBGROL(
  CodeGenerator* code_gen, FieldEngine& engine, const int direction
){
    // Operands: the bank of the area (in the low nibble) and the area. Its states that are on
    // move to the next ones (BGROL) or to the previous ones (BGROL2).
    engine.AddBackgroundArea(params_[1]->GetUnsigned() == 0 ? params_[2]->GetUnsigned() : -1);
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("background2d:area_roll(%1%, %2%)")
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned(), params_[2]->GetUnsigned()
      )
      % direction
    ).str());
}

void FieldBackgroundInstruction::ProcessCPPAL2(CodeGenerator* code_gen){
    // Operands: two bytes of banks, the source and destination palettes, the first color of each
    // and the number of colors minus one.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("background2d:palette_copy_colors(%1%, %2%, %3%, %4%, (%5%) + 1)")
      % params_[2]->GetUnsigned()
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned() >> 4, params_[4]->GetUnsigned()
      )
      % params_[3]->GetUnsigned()
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned() & 0xF, params_[5]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned() & 0xF, params_[6]->GetUnsigned()
      )
    ).str());
}

void FieldBackgroundInstruction::ProcessADPAL2(CodeGenerator* code_gen){
    // Operands: three bytes of banks, the source and destination palettes, the first color, the
    // signed values to add to blue, green and red, and the number of colors minus one.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("background2d:palette_add_colors(%1%, %2%, %3%, (%4%) + 1, %5%, %6%, %7%)")
      % params_[3]->GetUnsigned() % params_[4]->GetUnsigned()
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned() >> 4, params_[5]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[2]->GetUnsigned() & 0xF, params_[9]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned() & 0xF, params_[8]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned() >> 4, params_[7]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned() & 0xF, params_[6]->GetUnsigned()
      )
    ).str());
}

void FieldBackgroundInstruction::ProcessRTPAL(CodeGenerator* code_gen){
    // Operands: the banks, in four nibbles, the source and destination palettes, the places the
    // colors rotate and the number of colors minus one.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("background2d:palette_rotate(%1%, %2%, %3%, (%4%) + 1)")
      % params_[4]->GetUnsigned() % params_[5]->GetUnsigned()
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[3]->GetUnsigned(), params_[6]->GetUnsigned()
      )
      % params_[7]->GetUnsigned()
    ).str());
}

void FieldBackgroundInstruction::ProcessBGPDH(CodeGenerator* code_gen){
    // Depth of all the tiles of a background layer (2 or 3). The layer is a value, and the depth
    // can be a value or a variable (the bank is the first nibble).
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& depth = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), static_cast<int>(
        static_cast<int16_t>(params_[3]->GetUnsigned() & 0xFFFF)
      )
    );
    code_gen->AddOutputLine((
      boost::format("background2d:set_layer_depth(%1%, %2%)") % params_[2]->GetUnsigned()
        % depth
    ).str());
}

void FieldBackgroundInstruction::ProcessBGSCR(CodeGenerator* code_gen){
    // Speed at which a background layer scrolls by itself, on each axis. The layer is a value. X
    // and Y can be values or variables, with the bank in the first and second nibbles.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& x = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), static_cast<int>(
        static_cast<int16_t>(params_[3]->GetUnsigned() & 0xFFFF)
      )
    );
    const auto& y = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), static_cast<int>(
        static_cast<int16_t>(params_[4]->GetUnsigned() & 0xFFFF)
      )
    );
    code_gen->AddOutputLine((
      boost::format("background2d:set_layer_scroll(%1%, %2%, %3%)") % params_[2]->GetUnsigned()
        % x % y
    ).str());
}

void FieldBackgroundInstruction::ProcessBGON(CodeGenerator* code_gen, FieldEngine& engine){
    engine.AddBackgroundArea(params_[0]->GetUnsigned() == 0 ? params_[2]->GetUnsigned() : -1);
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& background_id = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& layer_id = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    code_gen->AddOutputLine(
      (boost::format("background2d:area_on(%1%, %2%)") % background_id % layer_id).str()
    );
}

void FieldBackgroundInstruction::ProcessBGOFF(CodeGenerator* code_gen, FieldEngine& engine){
    engine.AddBackgroundArea(params_[0]->GetUnsigned() == 0 ? params_[2]->GetUnsigned() : -1);
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& background_id = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& layer_id = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    code_gen->AddOutputLine(
      (boost::format("background2d:area_off(%1%, %2%)") % background_id % layer_id).str()
    );
}

void FieldBackgroundInstruction::ProcessBGCLR(CodeGenerator* code_gen, FieldEngine& engine){
    engine.AddBackgroundArea(params_[1]->GetUnsigned() == 0 ? params_[2]->GetUnsigned() : -1);
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& background_id = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    code_gen->AddOutputLine(
      (boost::format("background2d:area_clear(%1%)") % background_id).str()
    );
}

namespace{
    /**
     * Formats the number of colors of a palette opcode: the byte is the number minus one.
     */
    std::string PaletteCount(
      FieldCodeGenerator* cg, uint32 bank, uint32 value
    ){
        if (bank == 0) return std::to_string(value + 1);
        return "(" + FieldCodeGenerator::FormatValueOrVariable(cg->GetFormatter(), bank, value)
          + " + 1)";
    }
}

// The palette opcodes work on an array of palettes in memory (the "slots", 16 colors each) and on
// the palettes of the background (the "pages"). They are implemented by the palette of the 2D
// background, see BackgroundPalette. The meaning of the parameters and the arithmetic come from the
// opcode handlers of ff7.exe.

void FieldBackgroundInstruction::ProcessSTPAL(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& page = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& slot = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    const auto count = params_[4]->GetUnsigned() + 1;
    // Stores the first colors of a palette page in the array of palettes.
    code_gen->AddOutputLine((
      boost::format("background2d:palette_store(%1%, %2%, %3%)") % page % slot % count
    ).str());
}

void FieldBackgroundInstruction::ProcessLDPAL(CodeGenerator* code_gen, FieldEngine& engine){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& slot = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& page = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    engine.AddPalettePage(params_[1]->GetUnsigned() == 0 ? params_[3]->GetUnsigned() : -1);
    const auto count = params_[4]->GetUnsigned() + 1;
    // Loads the first colors of a palette page from the array of palettes.
    code_gen->AddOutputLine((
      boost::format("background2d:palette_load(%1%, %2%, %3%)") % slot % page % count
    ).str());
}

void FieldBackgroundInstruction::ProcessCPPAL(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& source = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    const auto count = params_[4]->GetUnsigned() + 1;
    code_gen->AddOutputLine((
      boost::format("background2d:palette_copy(%1%, %2%, %3%)") % source % destination % count
    ).str());
}

void FieldBackgroundInstruction::ProcessADPAL(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& source = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[6]->GetUnsigned()
    );
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[7]->GetUnsigned()
    );
    const auto& r = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[4]->GetUnsigned(), params_[10]->GetUnsigned()
    );
    const auto& g = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[3]->GetUnsigned(), params_[9]->GetUnsigned()
    );
    const auto& b = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[2]->GetUnsigned(), params_[8]->GetUnsigned()
    );
    const auto count = params_[11]->GetUnsigned() + 1;
    // Adds a signed value to each 5 bit channel of the colors of a palette in the array.
    code_gen->AddOutputLine((
      boost::format("background2d:palette_add(%1%, %2%, %3%, %4%, %5%, %6%)")
      % source % destination % r % g % b % count
    ).str());
}

void FieldBackgroundInstruction::ProcessMPPAL2(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& source = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[6]->GetUnsigned()
    );
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[7]->GetUnsigned()
    );
    const auto& r = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[4]->GetUnsigned(), params_[10]->GetUnsigned()
    );
    const auto& g = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[3]->GetUnsigned(), params_[9]->GetUnsigned()
    );
    const auto& b = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[2]->GetUnsigned(), params_[8]->GetUnsigned()
    );
    const auto count = params_[11]->GetUnsigned() + 1;
    // Multiplies each channel of the colors of a palette in the array (64 is 1.0).
    code_gen->AddOutputLine((
      boost::format("background2d:palette_multiply(%1%, %2%, 0, %6%, %3%, %4%, %5%)")
      % source % destination % r % g % b % count
    ).str());
}

void FieldBackgroundInstruction::ProcessMPPAL(CodeGenerator* code_gen){
    // Like MPPAL2, but only from a start color. The banks are: start color, blue, green, red and
    // the number of colors. The palettes in the array are always values.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto source = params_[6]->GetUnsigned();
    const auto destination = params_[7]->GetUnsigned();
    const auto& start = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[8]->GetUnsigned()
    );
    const auto& b = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[9]->GetUnsigned()
    );
    const auto& g = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[2]->GetUnsigned(), params_[10]->GetUnsigned()
    );
    const auto& r = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[3]->GetUnsigned(), params_[11]->GetUnsigned()
    );
    const auto count = PaletteCount(cg, params_[5]->GetUnsigned(), params_[12]->GetUnsigned());
    code_gen->AddOutputLine((
      boost::format("background2d:palette_multiply(%1%, %2%, %3%, %4%, %5%, %6%, %7%)")
      % source % destination % start % count % r % g % b
    ).str());
}

void FieldBackgroundInstruction::ProcessSTPLS(CodeGenerator* code_gen){
    auto source = params_[0]->GetUnsigned();
    auto destination = params_[1]->GetUnsigned();
    auto start_clut = params_[2]->GetUnsigned();
    auto num_entries = params_[3]->GetUnsigned() + 1;
    code_gen->AddOutputLine((
      boost::format("-- store palette %1% to position %2%, start CLUT index %3%, %4% entries")
      % source % destination % start_clut % num_entries
    ).str());
}

void FieldBackgroundInstruction::ProcessLDPLS(CodeGenerator* code_gen){
    auto source = params_[0]->GetUnsigned();
    auto destination = params_[1]->GetUnsigned();
    auto startClut = params_[2]->GetUnsigned();
    auto num_entries = params_[3]->GetUnsigned() + 1;
    code_gen->AddOutputLine((
      boost::format("-- load palette %2% from position %1%, start CLUT index %3%, %4% entries")
      % source % destination % startClut % num_entries
    ).str());
}
