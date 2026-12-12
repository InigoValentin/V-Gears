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

#include "installer/effects/X86Machine.h"
#include <algorithm>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <x86emu.h>

// x86emu.h defines short names as macros (u8, u32, R_EAX...), so it is only included here.

namespace{

    constexpr uint32_t PAGE = X86EMU_PAGE_SIZE;
    constexpr uint32_t STACK = 0x10000000;
    constexpr uint32_t STACK_SIZE = 0x00100000;

    /**
     * Return address of the calls made by this program: the emulation stops there.
     */
    constexpr uint32_t STOP = 0x30000000;

    /**
     * Block of the thread, which FS points to: Windows keeps the list of exception handlers at its start, which
     * functions with exception handling change.
     */
    constexpr uint32_t THREAD = 0x30010000;

    /**
     * Instructions a call can run, so wrong code can't run forever.
     */
    constexpr uint64_t MAX_INSTRUCTIONS = 10000000;

    /** Access rights of flat 32 bit segments. */
    constexpr uint16_t CODE_SEGMENT = 0xC9B;
    constexpr uint16_t DATA_SEGMENT = 0xC93;

    std::string Hex(uint32_t value){
        std::ostringstream text;
        text << "0x" << std::hex << value;
        return text.str();
    }

    uint32_t& Register(x86emu_t* emulator, unsigned int index){
        switch (index){
            case 0: return emulator->x86.R_EAX;
            case 1: return emulator->x86.R_ECX;
            case 2: return emulator->x86.R_EDX;
            case 3: return emulator->x86.R_EBX;
            case 4: return emulator->x86.R_ESP;
            case 5: return emulator->x86.R_EBP;
            case 6: return emulator->x86.R_ESI;
            default: return emulator->x86.R_EDI;
        }
    }
}

void X86Machine::EmulatorDeleter::operator()(x86emu_s* emulator) const{x86emu_done(emulator);}

X86Machine::X86Machine(const ExeImage& exe){
    // No memory can be used until it is added as a region.
    emulator_.reset(x86emu_new(0, 0));
    if (!emulator_) throw std::runtime_error("Can't create the emulator.");
    x86emu_t* emulator = emulator_.get();
    emulator->_private = this;
    x86emu_set_code_handler(emulator, &X86Machine::OnInstruction);
    x86emu_set_intr_handler(emulator, &X86Machine::OnInterrupt);
    memory_ = x86emu_set_memio_handler(emulator, &X86Machine::OnMemory);

    // All the sections are one region, as they can share pages.
    uint32_t first = UINT32_MAX, last = 0;
    for (const ExeImage::Section& section : exe.GetSections()){
        first = std::min(first, section.address);
        last = std::max(last, static_cast<uint32_t>(section.address + section.data.size()));
    }
    if (first >= last) throw std::runtime_error("The executable is empty.");
    first &= ~(PAGE - 1);
    last = (last + PAGE - 1) & ~(PAGE - 1);
    std::vector<uint8_t> image(last - first, 0);
    for (const ExeImage::Section& section : exe.GetSections())
        std::copy(section.data.begin(), section.data.end(), image.begin() + (section.address - first));
    // Regions are added before their pages are used, and never removed, so their data doesn't move.
    AddRegion(first, std::move(image));
    AddRegion(STACK, std::vector<uint8_t>(STACK_SIZE, 0));
    AddRegion(SCRATCH, std::vector<uint8_t>(SCRATCH_SIZE, 0));
    AddRegion(THREAD, std::vector<uint8_t>(PAGE, 0));

    emulator->x86.R_CR0 |= 1;
    for (int i = R_ES_INDEX; i <= R_GS_INDEX; i ++){
        emulator->x86.seg[i].base = i == R_FS_INDEX ? THREAD : 0;
        emulator->x86.seg[i].limit = i == R_FS_INDEX ? PAGE - 1 : UINT32_MAX;
        emulator->x86.seg[i].acc = i == R_CS_INDEX ? CODE_SEGMENT : DATA_SEGMENT;
    }
}

X86Machine::~X86Machine() = default;

void X86Machine::AddRegion(uint32_t address, std::vector<uint8_t> data){
    regions_.push_back({address, std::move(data)});
    Region& region = regions_.back();
    const uint32_t size = static_cast<uint32_t>(region.data.size());
    x86emu_set_perm(emulator_.get(), address, address + size - 1, X86EMU_PERM_RWX | X86EMU_PERM_VALID);
    for (uint32_t offset = 0; offset < size; offset += PAGE)
        x86emu_set_page(emulator_.get(), address + offset, region.data.data() + offset);
}

void X86Machine::Replace(uint32_t address, Replacement replacement, uint32_t argument_bytes){
    replacements_[address] = {std::move(replacement), argument_bytes};
}

int X86Machine::OnInstruction(x86emu_s* emulator){
    X86Machine* machine = static_cast<X86Machine*>(emulator->_private);
    if (!machine->error_.empty()) return 1;
    // Exceptions can't go through the emulator.
    try{
        while (true){
            const uint32_t address = emulator->x86.R_EIP;
            if (address == STOP){
                machine->returned_ = true;
                return 1;
            }
            const auto replacement = machine->replacements_.find(address);
            if (replacement != machine->replacements_.end()){
                const uint32_t value = replacement->second.first();
                // Return to the caller, removing the arguments if the function would.
                emulator->x86.R_EIP = machine->ReadDword(emulator->x86.R_ESP);
                emulator->x86.R_ESP += 4 + replacement->second.second;
                emulator->x86.R_EAX = value;
                continue;
            }
            if ((machine->ReadByte(address) & 0xF8) != 0xD8) return 0;
            machine->fpu_.Execute(*machine);
        }
    }
    catch (const std::exception& error){
        machine->error_ = std::string(error.what()) + " Running " + Hex(emulator->x86.R_EIP) + ".";
        return 1;
    }
}

int X86Machine::OnInterrupt(x86emu_s* emulator, uint8_t number, unsigned int){
    X86Machine* machine = static_cast<X86Machine*>(emulator->_private);
    if (machine->error_.empty()){
        machine->error_ = "Processor error " + std::to_string(number) + " at " + Hex(emulator->x86.saved_eip) + ".";
    }
    x86emu_stop(emulator);
    return 1;
}

unsigned int X86Machine::OnMemory(x86emu_s* emulator, uint32_t address, uint32_t* value, unsigned int type){
    X86Machine* machine = static_cast<X86Machine*>(emulator->_private);
    if ((type & ~0xFFu) == X86EMU_MEMIO_R){
        const unsigned int width = type & 0xFF;
        machine->NoteRead(address, width == X86EMU_MEMIO_32 ? 4 : width == X86EMU_MEMIO_16 ? 2 : 1);
    }
    const unsigned int failed = machine->memory_(emulator, address, value, type);
    if (failed && machine->error_.empty()){
        machine->error_ = "Invalid memory access at " + Hex(address) + ", from " + Hex(emulator->x86.saved_eip) + ".";
        x86emu_stop(emulator);
    }
    return failed;
}

void X86Machine::Call(uint32_t address, const std::initializer_list<uint32_t>& arguments){
    x86emu_t* emulator = emulator_.get();
    const uint32_t stack = STACK + STACK_SIZE - 0x100 - 4 * static_cast<uint32_t>(arguments.size() + 1);
    WriteDword(stack, STOP);
    uint32_t position = stack;
    for (uint32_t argument : arguments) WriteDword(position += 4, argument);
    emulator->x86.R_ESP = stack;
    emulator->x86.R_EBP = stack;
    emulator->x86.R_EIP = address;
    emulator->x86.R_EFLG = F_ALWAYS_ON;
    fpu_.Reset();
    returned_ = false;
    error_.clear();
    emulator->max_instr = emulator->x86.R_TSC + MAX_INSTRUCTIONS;
    x86emu_run(emulator, X86EMU_RUN_MAX_INSTR);
    if (!error_.empty()) throw std::runtime_error(error_);
    if (!returned_) throw std::runtime_error(
      "The function " + Hex(address) + " stopped at " + Hex(emulator->x86.R_EIP) + " before returning."
    );
}

uint32_t X86Machine::GetArgument(unsigned int index) const{return ReadDword(GetRegister(4) + 4 + 4 * index);}

uint32_t X86Machine::GetRegister(unsigned int index) const{return Register(emulator_.get(), index);}

uint32_t X86Machine::GetInstructionPointer() const{return emulator_->x86.R_EIP;}

void X86Machine::SetInstructionPointer(uint32_t address){emulator_->x86.R_EIP = address;}

void X86Machine::SetRegister(unsigned int index, uint32_t value){Register(emulator_.get(), index) = value;}

void X86Machine::SetAx(uint16_t value){emulator_->x86.R_AX = value;}

const uint8_t* X86Machine::Find(uint32_t address, unsigned int size) const{
    for (const Region& region : regions_){
        const uint32_t offset = address - region.address;
        if (address >= region.address && offset < region.data.size() && size <= region.data.size() - offset)
            return region.data.data() + offset;
    }
    throw std::runtime_error("Invalid memory access at " + Hex(address) + ".");
}

uint8_t* X86Machine::Find(uint32_t address, unsigned int size){
    return const_cast<uint8_t*>(static_cast<const X86Machine*>(this)->Find(address, size));
}

void X86Machine::Watch(uint32_t address){
    watching_ = true;
    watched_ = address;
    watched_read_ = false;
}

uint8_t X86Machine::ReadByte(uint32_t address) const{
    NoteRead(address, 1);
    return *Find(address, 1);
}

uint16_t X86Machine::ReadWord(uint32_t address) const{
    NoteRead(address, 2);
    const uint8_t* data = Find(address, 2);
    return static_cast<uint16_t>(data[0] | (data[1] << 8));
}

uint32_t X86Machine::ReadDword(uint32_t address) const{
    return ReadWord(address) | (static_cast<uint32_t>(ReadWord(address + 2)) << 16);
}

std::string X86Machine::ReadString(uint32_t address) const{
    std::string text;
    for (unsigned int i = 0; i < 64; i ++){
        const char c = static_cast<char>(ReadByte(address + i));
        if (c == '\0') break;
        text += c;
    }
    return text;
}

float X86Machine::ReadFloat(uint32_t address) const{
    const uint32_t bits = ReadDword(address);
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

void X86Machine::WriteFloat(uint32_t address, float value){
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    WriteDword(address, bits);
}

void X86Machine::WriteByte(uint32_t address, uint8_t value){*Find(address, 1) = value;}

void X86Machine::WriteWord(uint32_t address, uint16_t value){
    uint8_t* data = Find(address, 2);
    data[0] = static_cast<uint8_t>(value);
    data[1] = static_cast<uint8_t>(value >> 8);
}

void X86Machine::WriteDword(uint32_t address, uint32_t value){
    WriteWord(address, static_cast<uint16_t>(value));
    WriteWord(address + 2, static_cast<uint16_t>(value >> 16));
}
