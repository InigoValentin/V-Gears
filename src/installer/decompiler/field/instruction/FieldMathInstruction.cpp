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
#include "decompiler/field/instruction/FieldMathInstruction.h"
#include "decompiler/field/FieldEngine.h"
#include "decompiler/field/FieldCodeGenerator.h"
#include "decompiler/field/FieldDisassembler.h"

void FieldMathInstruction::ProcessInst(
  Function& func, ValueStack&, Engine* engine, CodeGenerator *code_gen
){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    FunctionMetaData md(func.metadata);
    //std::cout << "Math opcode: " << opcode_ << "\n";
    switch (opcode_){
        case OPCODES::PLUS_: ProcessSaturatedPLUS(code_gen); break;
        case OPCODES::PLUS2_: ProcessSaturatedPLUS2(code_gen); break;
        case OPCODES::MINUS_: ProcessSaturatedMINUS(code_gen); break;
        case OPCODES::MINUS2_: ProcessSaturatedMINUS2(code_gen); break;
        case OPCODES::INC_: ProcessSaturatedINC(code_gen); break;
        case OPCODES::INC2_: ProcessSaturatedINC2(code_gen); break;
        case OPCODES::DEC_: ProcessSaturatedDEC(code_gen); break;
        case OPCODES::DEC2_: ProcessSaturatedDEC2(code_gen); break;
        case OPCODES::RDMSD: ProcessRDMSD(code_gen); break;
        case OPCODES::SETBYTE:
        case OPCODES::SETWORD:
            ProcessSETBYTE_SETWORD(code_gen);
            break;
        case OPCODES::BITON: ProcessBITON(code_gen); break;
        case OPCODES::BITOFF: ProcessBITOFF(code_gen); break;
        case OPCODES::BITXOR: code_gen->WriteTodo(md.GetEntityName(), "BITXOR"); break;
        case OPCODES::PLUS:
        case OPCODES::PLUS2:
            ProcessPLUSx_MINUSx(code_gen, "+");
            break;
        case OPCODES::MINUS:
        case OPCODES::MINUS2:
            ProcessPLUSx_MINUSx(code_gen, "-");
            break;
        case OPCODES::MUL:
        case OPCODES::MUL2:
            ProcessPLUSx_MINUSx(code_gen, "*");
            break;
        case OPCODES::DIV:
        case OPCODES::DIV2:
            ProcessFunctionOfTwo(code_gen, "math_div");
            break;
        case OPCODES::MOD:
            {
                const uint32 source_bank = params_[0]->GetUnsigned();
                const uint32 sourceaddress__or_value = params_[2]->GetUnsigned();
                auto source = FieldCodeGenerator::FormatValueOrVariable(
                  cg->GetFormatter(), source_bank, sourceaddress__or_value
                );
                const uint32 dest_bank = params_[1]->GetUnsigned();
                const uint32 destaddress_ = params_[3]->GetUnsigned();
                auto dest = FieldCodeGenerator::FormatValueOrVariable(
                  cg->GetFormatter(), dest_bank, destaddress_
                );
                code_gen->AddOutputLine(
                  source + " = " + source + " % " + dest + code_gen->GetLanguage().LineTerminator()
                );
            }
        break;
        case OPCODES::MOD2: ProcessPLUSx_MINUSx(code_gen, "%"); break;
        case OPCODES::AND:
        case OPCODES::AND2:
            ProcessFunctionOfTwo(code_gen, "bit_and");
            break;
        case OPCODES::OR:
        case OPCODES::OR2:
            ProcessFunctionOfTwo(code_gen, "bit_or");
            break;
        case OPCODES::XOR:
        case OPCODES::XOR2:
            ProcessFunctionOfTwo(code_gen, "bit_xor");
            break;
        case OPCODES::INC:
        case OPCODES::INC2:
            ProcessINCx_DECx(code_gen, "+");
            break;
        case OPCODES::DEC:
        case OPCODES::DEC2:
            ProcessINCx_DECx(code_gen, "-");
            break;
        case OPCODES::RANDOM: ProcessRANDOM(code_gen); break;
        case OPCODES::LBYTE: code_gen->WriteTodo(md.GetEntityName(), "LBYTE"); break;
        case OPCODES::HBYTE: code_gen->WriteTodo(md.GetEntityName(), "HBYTE"); break;
        case OPCODES::TWOBYTE: Process2BYTE(code_gen); break;
        case OPCODES::SIN: ProcessTrigonometry(code_gen, "field_sin"); break;
        case OPCODES::COS: ProcessTrigonometry(code_gen, "field_cos"); break;
        default:
            code_gen->AddOutputLine(FieldCodeGenerator::FormatInstructionNotImplemented(
              md.GetEntityName(), address_, opcode_
            ));
    }
}

void FieldMathInstruction::Process2BYTE(CodeGenerator* code_gen){
    // Makes a word of two bytes. Operands: the banks of the destination, of the low byte, none
    // and of the high byte, and then the three addresses or values.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("%1% = (%2%) %% 256 + (%3%) %% 256 * 256")
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned(), params_[4]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned(), params_[5]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[3]->GetUnsigned(), params_[6]->GetUnsigned()
      )
    ).str());
}

void FieldMathInstruction::ProcessTrigonometry(CodeGenerator* code_gen, const std::string& function){
    // Operands: the banks of the angle, the multiplier, the value to add and the destination,
    // and then their values or addresses.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    code_gen->AddOutputLine((
      boost::format("%1% = %2%(%3%, %4%, %5%)")
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[3]->GetUnsigned(), params_[7]->GetUnsigned()
      )
      % function
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[0]->GetUnsigned(), params_[4]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[1]->GetUnsigned(), params_[5]->GetUnsigned()
      )
      % FieldCodeGenerator::FormatValueOrVariable(
        cg->GetFormatter(), params_[2]->GetUnsigned(), params_[6]->GetUnsigned()
      )
    ).str());
}

void FieldMathInstruction::ProcessSaturatedPLUS(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& lhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& rhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and negative wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% + %2%") % lhs % rhs).str());
    code_gen->AddOutputLine((boost::format("if (%1% > 255) then %1% = 255 end") % lhs).str());
}

void FieldMathInstruction::ProcessSaturatedPLUS2(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& lhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& rhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and negative wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% + %2%") % lhs % rhs).str());
    code_gen->AddOutputLine((boost::format("if (%1% > 32767) then %1% = 32767 end") % lhs).str());
}

void FieldMathInstruction::ProcessSaturatedMINUS(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& lhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& rhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and positive wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% - %2%") % lhs % rhs).str());
    code_gen->AddOutputLine((boost::format("if (%1% < 0) then %1% = 0 end") % lhs).str());
}

void FieldMathInstruction::ProcessSaturatedMINUS2(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& lhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& rhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and positive wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% - %2%") % lhs % rhs).str());
    code_gen->AddOutputLine((boost::format("if (%1% < 0) then %1% = 0 end") % lhs).str());
}

void FieldMathInstruction::ProcessSaturatedINC(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& dest = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[1]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and negative wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% + 1") % dest).str());
    code_gen->AddOutputLine((boost::format("if (%1% > 255) then %1% = 255 end") % dest).str());
}

void FieldMathInstruction::ProcessSaturatedINC2(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& dest = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[1]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and negative wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% + 1") % dest).str());
    code_gen->AddOutputLine((boost::format("if (%1% > 32767) then %1% = 32767 end") % dest).str());
}

void FieldMathInstruction::ProcessSaturatedDEC(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& dest = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[1]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and positive wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% - 1") % dest).str());
    code_gen->AddOutputLine((boost::format("if (%1% < 0) then %1% = 0 end") % dest).str());
}

void FieldMathInstruction::ProcessSaturatedDEC2(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& dest = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[1]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes and positive wrap-around.
    code_gen->AddOutputLine((boost::format("%1% = %1% - 1") % dest).str());
    code_gen->AddOutputLine((boost::format("if (%1% < 0) then %1% = 0 end") % dest).str());
}

void FieldMathInstruction::ProcessRDMSD(CodeGenerator* code_gen){
    // TODO: we don't have os.time...
    // TODO: RNG emulation?
    code_gen->AddOutputLine("-- RDMSD: the random generator is seeded by the engine");
}

void FieldMathInstruction::ProcessSETBYTE_SETWORD(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& source = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    // TODO: respect destination bank sizes (16-bit writes only affect low byte)
    code_gen->AddOutputLine((boost::format("%1% = %2%") % destination % source).str());
}

void FieldMathInstruction::ProcessBITON(CodeGenerator* code_gen){
    code_gen->AddOutputLine((boost::format("set_bank_bit(%1%, %2%, %3%, 1)")
      % params_[0]->GetUnsigned() % params_[2]->GetUnsigned() % params_[3]->GetUnsigned()
    ).str());
}

void FieldMathInstruction::ProcessBITOFF(CodeGenerator* code_gen){
    code_gen->AddOutputLine((boost::format("set_bank_bit(%1%, %2%, %3%, 0)")
      % params_[0]->GetUnsigned() % params_[2]->GetUnsigned() % params_[3]->GetUnsigned()
    ).str());
}

bool FieldMathInstruction::IsByteOperation() const{
    switch (opcode_){
        case OPCODES::PLUS:
        case OPCODES::MINUS:
        case OPCODES::MUL:
        case OPCODES::INC:
        case OPCODES::DEC:
            return true;
        default: return false;
    }
}

void FieldMathInstruction::ProcessPLUSx_MINUSx(CodeGenerator* code_gen, const std::string& op){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& lhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& rhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    // The byte variables wrap around (a script that counts down from zero relies on it, as the
    // palette animation of jumin does). The words are left as they are.
    if (IsByteOperation()){
        code_gen->AddOutputLine(
          (boost::format("%1% = (%1% %2% %3%) %% 256") % lhs % op % rhs).str()
        );
        return;
    }
    // TODO: repect destination bank sizes and wraparound
    code_gen->AddOutputLine((boost::format("%1% = %1% %2% %3%") % lhs % op % rhs).str());
}

void FieldMathInstruction::ProcessFunctionOfTwo(CodeGenerator* code_gen, const std::string& function){
    // The variable gets the result of a function (a bit operation, or a division) of its value and
    // the value or variable of the second operand, as PLUS does with the sum.
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    const auto& lhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[2]->GetUnsigned()
    );
    const auto& rhs = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[1]->GetUnsigned(), params_[3]->GetUnsigned()
    );
    code_gen->AddOutputLine((boost::format("%1% = %2%(%1%, %3%)") % lhs % function % rhs).str());
}

void FieldMathInstruction::ProcessINCx_DECx(CodeGenerator* code_gen, const std::string& op){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[1]->GetUnsigned()
    );
    if (IsByteOperation()){
        code_gen->AddOutputLine(
          (boost::format("%1% = (%1% %2% 1) %% 256") % destination % op).str()
        );
        return;
    }
    // TODO: repect destination bank sizes and wraparound
    code_gen->AddOutputLine((boost::format("%1% = %1% %2% 1") % destination % op).str());
}

void FieldMathInstruction::ProcessRANDOM(CodeGenerator* code_gen){
    FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
    // TODO: Check for assignment to value.
    const auto& destination = FieldCodeGenerator::FormatValueOrVariable(
      cg->GetFormatter(), params_[0]->GetUnsigned(), params_[1]->GetUnsigned()
    );
    // TODO: Respect destination bank sizes (16-bit writes only affect low byte).
    // TODO: RNG emulation?
    code_gen->AddOutputLine((boost::format("%1% = math.random(0, 255)") % destination).str());
}
