/*
 * Copyright (C) 2022 The V-Gears Team
 *
 * This file is part of V-Gears
 *
 * V-Gears is free software: you can redistribute it and/or modify it under
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.0 (GPLv3) of the License.
 *
 * V-Gears is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <boost/test/unit_test.hpp>
#include <stdexcept>
#include <vector>
#include "installer/effects/X86Machine.h"

namespace{

    constexpr uint32_t CODE = 0x401000;

    /**
     * An image with some code at CODE, filled to a page.
     */
    ExeImage MakeImage(std::vector<uint8_t> code){
        code.resize(0x1000, 0xCC);
        return ExeImage(std::vector<ExeImage::Section>{{CODE, code}});
    }
}

BOOST_AUTO_TEST_CASE(emulator_replaced_function){
    // push 7; call CODE + 0x100; add esp, 4; add eax, 1; ret
    X86Machine machine(MakeImage({0x6a, 0x07, 0xe8, 0xf9, 0, 0, 0, 0x83, 0xc4, 0x04, 0x83, 0xc0, 0x01, 0xc3}));
    machine.Replace(CODE + 0x100, [&](){return machine.GetArgument(0) * 2;});
    machine.Call(CODE);
    BOOST_CHECK_EQUAL(machine.GetRegister(0), 15u);
}

BOOST_AUTO_TEST_CASE(emulator_replaced_method){
    // push 5; push 7; call CODE + 0x100, which removes its arguments; add eax, ecx; ret
    X86Machine machine(MakeImage({0x6a, 0x05, 0x6a, 0x07, 0xe8, 0xf7, 0, 0, 0, 0x01, 0xc8, 0xc3}));
    machine.Replace(CODE + 0x100, [&](){return machine.GetArgument(0) * machine.GetArgument(1);}, 8);
    // The object of a method, in ECX, is kept by the call.
    machine.SetRegister(1, 4);
    machine.Call(CODE);
    BOOST_CHECK_EQUAL(machine.GetRegister(0), 39u);
}

BOOST_AUTO_TEST_CASE(emulator_floating_point_rounding){
    // The square root of the argument, truncated: fild, fsqrt, set the rounding in the control word, fistp.
    X86Machine machine(MakeImage({
      0xdb, 0x44, 0x24, 0x04, 0xd9, 0xfa, 0xd9, 0x7c, 0x24, 0xfc, 0x66, 0x81, 0x4c, 0x24, 0xfc, 0x00, 0x0c,
      0xd9, 0x6c, 0x24, 0xfc, 0xdb, 0x5c, 0x24, 0xf8, 0x8b, 0x44, 0x24, 0xf8, 0xc3
    }));
    machine.Call(CODE, {99});
    BOOST_CHECK_EQUAL(machine.GetRegister(0), 9u);
    // Each call starts with the registers empty and rounds as asked again.
    machine.Call(CODE, {144});
    BOOST_CHECK_EQUAL(machine.GetRegister(0), 12u);
}

BOOST_AUTO_TEST_CASE(emulator_floating_point_comparison){
    // 1 if the second argument is less than the first one: fild, fild, fcompp, fnstsw, sahf, jb.
    X86Machine machine(MakeImage({
      0xdb, 0x44, 0x24, 0x04, 0xdb, 0x44, 0x24, 0x08, 0xde, 0xd9, 0xdf, 0xe0, 0x9e, 0xb8, 0x01, 0, 0, 0,
      0x72, 0x05, 0xb8, 0, 0, 0, 0, 0xc3
    }));
    machine.Call(CODE, {5, 3});
    BOOST_CHECK_EQUAL(machine.GetRegister(0), 1u);
    machine.Call(CODE, {3, 5});
    BOOST_CHECK_EQUAL(machine.GetRegister(0), 0u);
}

BOOST_AUTO_TEST_CASE(emulator_errors){
    // mov eax, [0x50000000]; ret
    X86Machine outside(MakeImage({0xa1, 0, 0, 0, 0x50, 0xc3}));
    BOOST_CHECK_THROW(outside.Call(CODE), std::runtime_error);
    // jmp to itself.
    X86Machine endless(MakeImage({0xeb, 0xfe}));
    BOOST_CHECK_THROW(endless.Call(CODE), std::runtime_error);
    // xor ecx, ecx; div ecx; ret
    X86Machine division(MakeImage({0x31, 0xc9, 0xf7, 0xf1, 0xc3}));
    BOOST_CHECK_THROW(division.Call(CODE), std::runtime_error);
    // An unsupported floating point instruction: fptan.
    X86Machine unsupported(MakeImage({0xd9, 0xf2, 0xc3}));
    BOOST_CHECK_THROW(unsupported.Call(CODE), std::runtime_error);
    // An error doesn't stop the next call.
    X86Machine machine(MakeImage({0xc3, 0xd9, 0xf2}));
    BOOST_CHECK_THROW(machine.Call(CODE + 1), std::runtime_error);
    BOOST_CHECK_NO_THROW(machine.Call(CODE));
}

BOOST_AUTO_TEST_CASE(emulator_watched_byte){
    // mov eax, [esp + 4]; mov al, [eax]; ret
    X86Machine machine(MakeImage({0x8b, 0x44, 0x24, 0x04, 0x8a, 0x00, 0xc3}));
    const uint32_t byte = X86Machine::SCRATCH + 2;
    machine.WriteByte(byte, 7);
    machine.Watch(byte);
    // Writing it, and reading the ones next to it, isn't reading it.
    machine.WriteByte(byte, 8);
    machine.Call(CODE, {byte - 1});
    machine.Call(CODE, {byte + 1});
    BOOST_CHECK(!machine.WasRead());
    machine.Call(CODE, {byte});
    BOOST_CHECK(machine.WasRead());
    // Reads of this program count too, also as part of a number.
    machine.Watch(byte);
    BOOST_CHECK(!machine.WasRead());
    machine.ReadDword(byte - 2);
    BOOST_CHECK(machine.WasRead());
}
