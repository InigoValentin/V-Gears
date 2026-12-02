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
#include "decompiler/field/instruction/FieldControlFlowInstruction.h"
#include "decompiler/field/FieldEngine.h"
#include "decompiler/field/FieldCodeGenerator.h"
#include "decompiler/field/FieldDisassembler.h"

InstPtr FieldControlFlowInstruction::Create(){return new FieldControlFlowInstruction();}

void FieldControlFlowInstruction::ProcessInst(
  Function& func, ValueStack&, Engine* engine, CodeGenerator *code_gen
){
    FieldEngine& eng = static_cast<FieldEngine&>(*engine);
    FunctionMetaData md(func.metadata);
    switch (opcode_){
        case OPCODES::RET:
            // A few notes in RET.
            // - Lua requires all functions to end with a return.
            // - Lua doesn's like returns if not followed by an end.
            // - Don't add a return statement to on_start functions.
            //     Game 'init' and 'main' code is concatenated in V-Gears. If the
            //     'main' return is kept, the code of 'main' is never executed.
            //     There are safeguards forfunctions without a return in the end,
            //     so it's OK not to include it here.
            // - The engine runs on_update again every time it finishes. In the original game a
            //     script that returns is over for good, so on_update is marked as finished.
            if (func.name == "on_update")
                code_gen->AddOutputLine(FieldCodeGenerator::ON_UPDATE_FINISHED_STATEMENT);
            if (func.name != "on_start") code_gen->AddOutputLine("do return 0 end");
            break;
        case OPCODES::REQ: ProcessREQ(code_gen, eng); break;
        case OPCODES::REQSW: ProcessREQSW(code_gen, eng); break;
        case OPCODES::REQEW: ProcessREQEW(code_gen, eng); break;
        case OPCODES::PREQ: ProcessPartyRequest(code_gen, "request"); break;
        case OPCODES::PRQSW: ProcessPartyRequest(code_gen, "start_sync"); break;
        case OPCODES::PRQEW: ProcessPartyRequest(code_gen, "end_sync"); break;
        case OPCODES::RETTO: ProcessRETTO(code_gen, eng, md.GetEntityName()); break;
        case OPCODES::WAIT: ProcessWAIT(code_gen); break;
        default:
            code_gen->AddOutputLine(FieldCodeGenerator::FormatInstructionNotImplemented(
              md.GetEntityName(), address_, opcode_
            ));
    }
}

void FieldControlFlowInstruction::ProcessPartyRequest(
  CodeGenerator* code_gen, const std::string& mode
){
    // Operands: the slot of the party (0 is the leader), the priority and the index of the script.
    // The entity is the one of the character in that slot, which is known when running.
    const auto script_index = params_[2]->GetUnsigned();
    const std::string script_name
      = (script_index == 1) ? "on_interact" : "script_" + std::to_string(script_index);
    code_gen->AddOutputLine((
      boost::format("party_request(%1%, \"%2%\", %3%, \"%4%\")")
      % params_[0]->GetSigned() % script_name % params_[1]->GetUnsigned() % mode
    ).str());
}

void FieldControlFlowInstruction::ProcessREQ(
  CodeGenerator* code_gen, const FieldEngine& engine
){
    // Some scripts ask for a script that the entity doesn't have (niv_ti2): it does nothing.
    try{
        FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
        const auto& entity = engine.EntityByIndex(params_[0]->GetSigned());
        const auto& script_name = cg->GetFormatter().GetFriendlyFunctionName(
          entity.GetName(), entity.FunctionByIndex(params_[2]->GetUnsigned())
        );
        auto priority = params_[1]->GetUnsigned();
        code_gen->AddOutputLine((
          boost::format("script:request(Script.ENTITY, \"%1%\", \"%2%\", %3%)")
          % entity.GetName() % script_name % priority
        ).str());
    }
    catch (const DecompilerException&){
        code_gen->AddOutputLine((
          boost::format("-- ERROR call to non existing function index %1%")
          % params_[2]->GetUnsigned()
        ).str());
    }
}

void FieldControlFlowInstruction::ProcessREQSW(
  CodeGenerator* code_gen, const FieldEngine& engine
){
    // Some scripts ask for a script that the entity doesn't have (niv_ti2): it does nothing.
    try{
        FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
        const auto& entity = engine.EntityByIndex(params_[0]->GetSigned());
        const auto& script_name = cg->GetFormatter().GetFriendlyFunctionName(
          entity.GetName(), entity.FunctionByIndex(params_[2]->GetUnsigned())
        );
        auto priority = params_[1]->GetUnsigned();
        code_gen->AddOutputLine((
          boost::format("script:request_start_sync(Script.ENTITY, \"%1%\", \"%2%\", %3%)")
          % entity.GetName() % script_name % priority
        ).str());
    }
    catch (const DecompilerException&){
        code_gen->AddOutputLine((
          boost::format("-- ERROR call to non existing function index %1%")
          % params_[2]->GetUnsigned()
        ).str());
    }
}

void FieldControlFlowInstruction::ProcessREQEW(
  CodeGenerator* code_gen, const FieldEngine& engine
){
    try{
        FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
        const auto& entity = engine.EntityByIndex(params_[0]->GetSigned());
        const auto& script_name = cg->GetFormatter().GetFriendlyFunctionName(
          entity.GetName(), entity.FunctionByIndex(params_[2]->GetUnsigned())
        );
        auto priority = params_[1]->GetUnsigned();
        code_gen->AddOutputLine((
          boost::format("script:request_end_sync(Script.ENTITY, \"%1%\", \"%2%\", %3%)")
          % entity.GetName() % script_name % priority
        ).str());
    }
    catch (const DecompilerException&){
        code_gen->AddOutputLine((
          boost::format("-- ERROR call to non existing function index %1%")
          % params_[2]->GetUnsigned()
        ).str());
    }
}

void FieldControlFlowInstruction::ProcessRETTO(
  CodeGenerator* code_gen, const FieldEngine& engine, const std::string& entity
){
    // Operands: the priority and the index of a script of the entity, which goes on instead of
    // this one.
    const auto priority = params_[0]->GetUnsigned();
    const auto index = params_[1]->GetUnsigned();
    try{
        FieldCodeGenerator* cg = static_cast<FieldCodeGenerator*>(code_gen);
        const auto& current = engine.EntityByName(entity);
        const auto& script_name = cg->GetFormatter().GetFriendlyFunctionName(
          current.GetName(), current.FunctionByIndex(index)
        );
        // The last priority is the one of the main loop: it is replaced too, so it doesn't start
        // again.
        if (priority == 7) code_gen->AddOutputLine("self.on_update_finished = true");
        code_gen->AddOutputLine((
          boost::format("script:request(Script.ENTITY, \"%1%\", \"%2%\", %3%)")
          % current.GetName() % script_name % priority
        ).str());
        code_gen->AddOutputLine("do return 0 end");
    }
    catch (const DecompilerException&){
        code_gen->AddOutputLine((
          boost::format("-- ERROR call to non existing function index %1%") % index
        ).str());
    }
}

void FieldControlFlowInstruction::ProcessWAIT(CodeGenerator* code_gen){
    code_gen->AddOutputLine((
      boost::format("script:wait(%1%)") % (params_[0]->GetUnsigned() / 30.0f)
    ).str());
}
