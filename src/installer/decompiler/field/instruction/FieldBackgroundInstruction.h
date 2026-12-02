/*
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

#pragma once

#include "decompiler/instruction/KernelCallInstruction.h"
#include "decompiler/field/FieldEngine.h"

/**
 * A background instruction.
 */
class FieldBackgroundInstruction : public KernelCallInstruction{

    public:

        /**
         * Processes the instruction.
         *
         * @param[in] func Function to process.
         * @param[out] stack Function stack.
         * @param[in] engine Engine. Unused
         * @param[in,out] code_gen Code generator to append lines.
         */
        virtual void ProcessInst(
          Function& func, ValueStack &stack, Engine* engine, CodeGenerator* code_gen
        ) override;

    private:

        /**
         * Processes BGROL and BGROL2.
         *
         * @param[in,out] code_gen Code generator to append lines.
         * @param[in] engine Engine, to report the area.
         * @param[in] direction 1 or -1.
         */
        void ProcessBGROL(
          CodeGenerator* code_gen, FieldEngine& engine, const int direction
        );

        /**
         * Copies colors between palettes.
         *
         * @param[in,out] code_gen Code generator to append lines.
         */
        void ProcessCPPAL2(CodeGenerator* code_gen);

        /**
         * Adds to some colors of a palette.
         *
         * @param[in,out] code_gen Code generator to append lines.
         */
        void ProcessADPAL2(CodeGenerator* code_gen);

        /**
         * Rotates the colors of a palette.
         *
         * @param[in,out] code_gen Code generator to append lines.
         */
        void ProcessRTPAL(CodeGenerator* code_gen);

        void ProcessBGPDH(CodeGenerator* code_gen);

        void ProcessBGSCR(CodeGenerator* code_gen);

        void ProcessBGON(CodeGenerator* code_gen, FieldEngine& engine);
        void ProcessBGOFF(CodeGenerator* code_gen, FieldEngine& engine);
        void ProcessBGCLR(CodeGenerator* code_gen, FieldEngine& engine);
        void ProcessSTPAL(CodeGenerator* code_gen);
        void ProcessLDPAL(CodeGenerator* code_gen, FieldEngine& engine);
        void ProcessCPPAL(CodeGenerator* code_gen);
        void ProcessADPAL(CodeGenerator* code_gen);
        void ProcessMPPAL(CodeGenerator* code_gen);
        void ProcessMPPAL2(CodeGenerator* code_gen);
        void ProcessSTPLS(CodeGenerator* code_gen);
        void ProcessLDPLS(CodeGenerator* code_gen);
};
