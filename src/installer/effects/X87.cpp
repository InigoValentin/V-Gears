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

#include "installer/effects/X87.h"
#include <cmath>
#include <limits>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include "installer/effects/X86Machine.h"

namespace{

    /** Condition bits of the status word. */
    constexpr uint16_t C0 = 0x0100;
    constexpr uint16_t C1 = 0x0200;
    constexpr uint16_t C2 = 0x0400;
    constexpr uint16_t C3 = 0x4000;

    constexpr double PI = 3.14159265358979323846;

    /**
     * The arithmetic operations, as numbered by the instructions with a memory operand.
     */
    double Operate(unsigned int operation, double first, double second){
        switch (operation){
            case 0: return first + second;
            case 1: return first * second;
            case 4: return first - second;
            case 5: return second - first;
            case 6: return first / second;
            default: return second / first;
        }
    }

    template<typename Target, typename Source> Target BitCast(Source source){
        static_assert(sizeof(Target) == sizeof(Source), "Sizes must match");
        Target target;
        std::memcpy(&target, &source, sizeof(target));
        return target;
    }

    /**
     * Converts to an integer, giving the smallest one if it doesn't fit, as the processor does.
     */
    int64_t ToInteger(double value, unsigned int bits){
        const double limit = std::ldexp(1.0, static_cast<int>(bits) - 1);
        if (!(value >= -limit && value < limit)) return static_cast<int64_t>(~uint64_t{0} << (bits - 1));
        return static_cast<int64_t>(value);
    }
}

void X87::Reset(){
    used_.fill(false);
    top_ = 0;
    control_ = 0x37F;
    condition_ = 0;
}

void X87::Push(double value){
    top_ = (top_ + 7) % 8;
    if (used_[top_]) throw std::runtime_error("Floating point stack overflow.");
    used_[top_] = true;
    registers_[top_] = value;
}

double X87::Pop(){
    const double value = St(0);
    used_[top_] = false;
    top_ = (top_ + 1) % 8;
    return value;
}

double& X87::St(unsigned int index){
    if (!IsUsed(index)) throw std::runtime_error("Floating point register is empty.");
    return registers_[(top_ + index) % 8];
}

bool X87::IsUsed(unsigned int index) const{return used_[(top_ + index) % 8];}

void X87::Compare(double first, double second){
    if (std::isnan(first) || std::isnan(second)) condition_ = C0 | C2 | C3;
    else if (first < second) condition_ = C0;
    else if (first == second) condition_ = C3;
    else condition_ = 0;
}

double X87::Round(double value) const{
    switch ((control_ >> 10) & 3){
        case 1: return std::floor(value);
        case 2: return std::ceil(value);
        case 3: return std::trunc(value);
        default: return std::nearbyint(value);
    }
}

void X87::Execute(X86Machine& machine){
    const uint32_t start = machine.GetInstructionPointer();
    uint32_t next = start;
    const auto fetch = [&](unsigned int bytes){
        uint32_t value = 0;
        for (unsigned int i = 0; i < bytes; i ++)
            value |= static_cast<uint32_t>(machine.ReadByte(next ++)) << (8 * i);
        return value;
    };
    const uint8_t opcode = static_cast<uint8_t>(fetch(1));
    const uint8_t modrm = static_cast<uint8_t>(fetch(1));
    const unsigned int mod = modrm >> 6;
    const unsigned int reg = (modrm >> 3) & 7;
    const unsigned int rm = modrm & 7;
    const auto unsupported = [&](){
        std::ostringstream text;
        text << "Unsupported floating point instruction " << std::hex << static_cast<int>(opcode) << " "
             << static_cast<int>(modrm) << " at 0x" << start << ".";
        throw std::runtime_error(text.str());
    };

    if (mod != 3){
        // Address of the memory operand.
        uint32_t address = 0;
        if (rm == 4){
            const uint8_t sib = static_cast<uint8_t>(fetch(1));
            const unsigned int index = (sib >> 3) & 7;
            const unsigned int base = sib & 7;
            if (index != 4) address = machine.GetRegister(index) << (sib >> 6);
            if (base == 5 && mod == 0) address += fetch(4);
            else address += machine.GetRegister(base);
        }
        else if (rm == 5 && mod == 0) address = fetch(4);
        else address = machine.GetRegister(rm);
        if (mod == 1) address += static_cast<uint32_t>(static_cast<int8_t>(fetch(1)));
        else if (mod == 2) address += fetch(4);

        const auto read64 = [&](){
            return machine.ReadDword(address) | (static_cast<uint64_t>(machine.ReadDword(address + 4)) << 32);
        };
        const auto write64 = [&](uint64_t value){
            machine.WriteDword(address, static_cast<uint32_t>(value));
            machine.WriteDword(address + 4, static_cast<uint32_t>(value >> 32));
        };
        const auto arithmetic = [&](double operand){
            if (reg == 2 || reg == 3){
                Compare(St(0), operand);
                if (reg == 3) Pop();
            }
            else St(0) = Operate(reg, St(0), operand);
        };
        switch (opcode){
            case 0xD8: arithmetic(BitCast<float>(machine.ReadDword(address))); break;
            case 0xDC: arithmetic(BitCast<double>(read64())); break;
            case 0xDA: arithmetic(static_cast<int32_t>(machine.ReadDword(address))); break;
            case 0xDE: arithmetic(static_cast<int16_t>(machine.ReadWord(address))); break;
            case 0xD9:
                if (reg == 0) Push(BitCast<float>(machine.ReadDword(address)));
                else if (reg == 2 || reg == 3){
                    machine.WriteDword(address, BitCast<uint32_t>(static_cast<float>(St(0))));
                    if (reg == 3) Pop();
                }
                else if (reg == 5) control_ = machine.ReadWord(address);
                else if (reg == 7) machine.WriteWord(address, control_);
                else unsupported();
                break;
            case 0xDD:
                if (reg == 0) Push(BitCast<double>(read64()));
                else if (reg == 2 || reg == 3){
                    write64(BitCast<uint64_t>(St(0)));
                    if (reg == 3) Pop();
                }
                else if (reg == 7) machine.WriteWord(address, static_cast<uint16_t>(condition_ | (top_ << 11)));
                else unsupported();
                break;
            case 0xDB:
                if (reg == 0) Push(static_cast<int32_t>(machine.ReadDword(address)));
                else if (reg == 5){
                    // A number of 10 bytes: the bits, then the sign and the exponent.
                    const uint16_t top = machine.ReadWord(address + 8);
                    const int exponent = top & 0x7FFF;
                    const uint64_t bits = read64();
                    double value = std::ldexp(static_cast<double>(bits), exponent - 16383 - 63);
                    if (exponent == 0x7FFF){
                        value = (bits << 1) == 0 ? std::numeric_limits<double>::infinity()
                          : std::numeric_limits<double>::quiet_NaN();
                    }
                    Push((top & 0x8000) ? -value : value);
                }
                else if (reg == 2 || reg == 3){
                    machine.WriteDword(address, static_cast<uint32_t>(ToInteger(Round(St(0)), 32)));
                    if (reg == 3) Pop();
                }
                else unsupported();
                break;
            default:
                if (reg == 0) Push(static_cast<int16_t>(machine.ReadWord(address)));
                else if (reg == 2 || reg == 3){
                    machine.WriteWord(address, static_cast<uint16_t>(ToInteger(Round(St(0)), 16)));
                    if (reg == 3) Pop();
                }
                else if (reg == 5) Push(static_cast<double>(static_cast<int64_t>(read64())));
                else if (reg == 7){
                    write64(static_cast<uint64_t>(ToInteger(Round(St(0)), 64)));
                    Pop();
                }
                else unsupported();
        }
    }
    else if (opcode == 0xD8){
        if (reg == 2 || reg == 3){
            Compare(St(0), St(rm));
            if (reg == 3) Pop();
        }
        else St(0) = Operate(reg, St(0), St(rm));
    }
    else if ((opcode == 0xDC || opcode == 0xDE) && reg != 2 && reg != 3){
        // The result goes to the other register, and the subtractions and divisions are numbered the other way round.
        const unsigned int operation = reg >= 4 ? reg ^ 1 : reg;
        St(rm) = Operate(operation, St(rm), St(0));
        if (opcode == 0xDE) Pop();
    }
    else if (opcode == 0xDE && modrm == 0xD9){
        Compare(St(0), St(1));
        Pop();
        Pop();
    }
    else if (opcode == 0xDA && modrm == 0xE9){
        Compare(St(0), St(1));
        Pop();
        Pop();
    }
    else if (opcode == 0xD9){
        if (reg == 0) Push(St(rm));
        else if (reg == 1) std::swap(St(0), St(rm));
        else switch (modrm){
            case 0xD0: break;
            case 0xE0: St(0) = -St(0); break;
            case 0xE1: St(0) = std::fabs(St(0)); break;
            case 0xE4: Compare(St(0), 0.0); break;
            case 0xE5:{
                if (!IsUsed(0)) condition_ = C3 | C0;
                else{
                    const double value = St(0);
                    switch (std::fpclassify(value)){
                        case FP_NAN: condition_ = C0; break;
                        case FP_INFINITE: condition_ = C2 | C0; break;
                        case FP_ZERO: condition_ = C3; break;
                        case FP_SUBNORMAL: condition_ = C3 | C2; break;
                        default: condition_ = C2;
                    }
                    if (std::signbit(value)) condition_ |= C1;
                }
                break;
            }
            case 0xE8: Push(1.0); break;
            case 0xE9: Push(std::log2(10.0)); break;
            case 0xEA: Push(std::log2(std::exp(1.0))); break;
            case 0xEB: Push(PI); break;
            case 0xEC: Push(std::log10(2.0)); break;
            case 0xED: Push(std::log(2.0)); break;
            case 0xEE: Push(0.0); break;
            case 0xF3:{
                const double x = Pop();
                St(0) = std::atan2(St(0), x);
                break;
            }
            case 0xFA: St(0) = std::sqrt(St(0)); break;
            case 0xFC: St(0) = Round(St(0)); break;
            case 0xFE:
            case 0xFF:
                // Angles too big are left as they are, and C2 says it.
                if (std::fabs(St(0)) >= std::ldexp(1.0, 63)) condition_ |= C2;
                else{
                    St(0) = modrm == 0xFE ? std::sin(St(0)) : std::cos(St(0));
                    condition_ &= ~C2;
                }
                break;
            default: unsupported();
        }
    }
    else if (opcode == 0xDD){
        if (reg == 0){
            used_[(top_ + rm) % 8] = false;
        }
        else if (reg == 2 || reg == 3){
            const double value = St(0);
            registers_[(top_ + rm) % 8] = value;
            used_[(top_ + rm) % 8] = true;
            if (reg == 3) Pop();
        }
        else if (reg == 4 || reg == 5){
            Compare(St(0), St(rm));
            if (reg == 5) Pop();
        }
        else unsupported();
    }
    else if (opcode == 0xDB && modrm == 0xE2) condition_ = 0;
    else if (opcode == 0xDB && modrm == 0xE3) Reset();
    else if (opcode == 0xDF && modrm == 0xE0)
        machine.SetAx(static_cast<uint16_t>(condition_ | (top_ << 11)));
    else unsupported();

    machine.SetInstructionPointer(next);
}
