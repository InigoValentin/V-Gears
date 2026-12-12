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
#include <functional>
#include <map>
#include <string>
#include <memory>
#include <vector>
#include "installer/effects/ExeImage.h"
#include "installer/effects/X87.h"

struct x86emu_s;

/**
 * An emulated 32 bit x86 machine with an executable loaded.
 *
 * The code can only see the memory of the machine. Functions of the executable can be replaced with functions of this
 * program.
 */
class X86Machine{

    public:

        /**
         * A function that replaces one of the executable. It gets its arguments with GetArgument and returns the value
         * for the caller.
         */
        using Replacement = std::function<uint32_t()>;

        /**
         * Free memory of the machine for the data made by this program.
         */
        static constexpr uint32_t SCRATCH = 0x20000000;

        /**
         * Size of the free memory.
         */
        static constexpr uint32_t SCRATCH_SIZE = 0x00100000;

        /**
         * Creates a machine and loads an executable.
         *
         * @param[in] exe The executable.
         */
        explicit X86Machine(const ExeImage& exe);

        ~X86Machine();

        X86Machine(const X86Machine&) = delete;
        X86Machine& operator=(const X86Machine&) = delete;

        /**
         * Replaces a function of the executable.
         *
         * @param[in] address Address of the function.
         * @param[in] replacement What is done instead.
         * @param[in] argument_bytes Bytes of arguments that the function removes from the stack when it returns, as
         * in the stdcall and thiscall conventions. 0 for the cdecl convention, where the caller removes them.
         */
        void Replace(uint32_t address, Replacement replacement, uint32_t argument_bytes = 0);

        /**
         * Calls a function of the executable.
         *
         * @param[in] address Address of the function.
         * @param[in] arguments Its arguments, in order.
         * @throws std::runtime_error if the code fails or doesn't end.
         */
        void Call(uint32_t address, const std::initializer_list<uint32_t>& arguments = {});

        /**
         * Gets an argument of the function being replaced.
         *
         * @param[in] index Position of the argument.
         * @return The argument.
         */
        uint32_t GetArgument(unsigned int index) const;

        /**
         * Gets a 32 bit register.
         *
         * @param[in] index Number of the register in the instructions: EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI.
         * @return Its value.
         */
        uint32_t GetRegister(unsigned int index) const;

        uint32_t GetInstructionPointer() const;
        void SetInstructionPointer(uint32_t address);

        /**
         * Sets a 32 bit register, such as ECX for the object of a method. Calls keep it.
         *
         * @param[in] index Number of the register, as in GetRegister.
         * @param[in] value The value.
         */
        void SetRegister(unsigned int index, uint32_t value);

        /**
         * Sets the lower half of EAX.
         */
        void SetAx(uint16_t value);

        /**
         * Notes from now on whether a byte is read, by the code or by this program. Only one byte can be watched.
         *
         * @param[in] address Address of the byte.
         */
        void Watch(uint32_t address);

        /**
         * @return True if the watched byte has been read.
         */
        bool WasRead() const{return watched_read_;}

        uint8_t ReadByte(uint32_t address) const;
        float ReadFloat(uint32_t address) const;
        void WriteFloat(uint32_t address, float value);
        uint16_t ReadWord(uint32_t address) const;
        uint32_t ReadDword(uint32_t address) const;
        std::string ReadString(uint32_t address) const;
        void WriteByte(uint32_t address, uint8_t value);
        void WriteWord(uint32_t address, uint16_t value);
        void WriteDword(uint32_t address, uint32_t value);

    private:

        /**
         * A block of the memory of the machine.
         */
        struct Region{
            uint32_t address;
            std::vector<uint8_t> data;
        };

        /**
         * Called by the emulator before every instruction: does the replaced functions and the floating point
         * instructions, which the emulator doesn't know.
         *
         * @return Non zero to stop.
         */
        static int OnInstruction(x86emu_s* emulator);

        static int OnInterrupt(x86emu_s* emulator, uint8_t number, unsigned int type);

        static unsigned int OnMemory(x86emu_s* emulator, uint32_t address, uint32_t* value, unsigned int type);

        void AddRegion(uint32_t address, std::vector<uint8_t> data);

        /**
         * @return Where the bytes of an address are.
         * @throws std::runtime_error if they aren't all in a region.
         */
        uint8_t* Find(uint32_t address, unsigned int size);
        const uint8_t* Find(uint32_t address, unsigned int size) const;

        /** Notes a read of some bytes, for the watched one. */
        void NoteRead(uint32_t address, unsigned int size) const{
            if (watching_ && watched_ - address < size) watched_read_ = true;
        }

        struct EmulatorDeleter{void operator()(x86emu_s* emulator) const;};

        std::unique_ptr<x86emu_s, EmulatorDeleter> emulator_;

        /** The memory handler of the emulator. */
        unsigned int (*memory_)(x86emu_s*, uint32_t, uint32_t*, unsigned int) = nullptr;

        std::vector<Region> regions_;

        std::map<uint32_t, std::pair<Replacement, uint32_t>> replacements_;

        X87 fpu_;

        bool watching_ = false;
        uint32_t watched_ = 0;
        mutable bool watched_read_ = false;

        /** Set when the called function returns. */
        bool returned_ = false;

        /**
         * First error of the call, thrown when it ends.
         */
        std::string error_;
};
