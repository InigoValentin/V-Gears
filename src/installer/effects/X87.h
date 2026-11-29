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

#pragma once

#include <cstdint>
#include <array>

class X86Machine;

/**
 * The floating point unit of an x86 processor, which libx86emu doesn't have.
 *
 * It has the instructions used by the code of the game, in 32 bit addressing without segment prefixes. Numbers are
 * kept with double precision.
 */
class X87{

    public:

        /**
         * Empties the registers and restores the control word.
         */
        void Reset();

        /**
         * Runs the floating point instruction at the instruction pointer, and moves past it.
         *
         * @param[in,out] machine The machine.
         * @throws std::runtime_error if the instruction isn't supported or the register stack overflows.
         */
        void Execute(X86Machine& machine);

    private:

        void Push(double value);
        double Pop();
        double& St(unsigned int index);
        bool IsUsed(unsigned int index) const;

        /**
         * Sets the condition bits of a comparison.
         */
        void Compare(double first, double second);

        /**
         * Rounds a number as the control word says.
         */
        double Round(double value) const;

        std::array<double, 8> registers_{};
        std::array<bool, 8> used_{};
        unsigned int top_ = 0;
        uint16_t control_ = 0x37F;
        uint16_t condition_ = 0;
};
