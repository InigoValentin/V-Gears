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
#include <string>
#include "installer/decompiler/field/FieldDecompiler.h"

namespace{

    typedef std::vector<unsigned char> Code;

    std::string Decompile(const Code& instructions){
        std::vector<unsigned char> script(104, 0);
        script[0] = 0x02;
        script[1] = 0x05;
        script[2] = 1;
        script[9] = 2;
        script[32] = 'D'; script[33] = 'o'; script[34] = 'o'; script[35] = 'r';
        for (size_t index = 0; index < 32; ++index) script[40 + index * 2] = 104;
        script.insert(script.end(), instructions.begin(), instructions.end());
        script.push_back(0);   // RET
        script[4] = static_cast<unsigned char>(script.size());
        script[5] = static_cast<unsigned char>(script.size() >> 8);
        FieldScriptFormatter formatter;
        return FieldDecompiler::Decompile("synthetic", script, formatter).luaScript;
    }

    bool Has(const std::string& text, const std::string& part){return text.find(part) != std::string::npos;}

    // IFUB: opcode, banks, 1 byte source, 1 byte destination, type, jump. A jump of 3 goes to just after the
    // NOP and RET that are the body, so the condition is the only thing that matters.
    std::string Ifub(unsigned char type, unsigned char banks = 0x00, unsigned char source = 0x10, unsigned char dest = 0x05){
        return Decompile({0x14, banks, source, dest, type, 0x03, 0x5F, 0x00});
    }

    // IFSW: the same, with 16 bit source and destination.
    std::string Ifsw(unsigned char type, unsigned source, unsigned dest){
        return Decompile({
            0x16, 0x00, static_cast<unsigned char>(source & 0xFF), static_cast<unsigned char>(source >> 8),
            static_cast<unsigned char>(dest & 0xFF), static_cast<unsigned char>(dest >> 8), type, 0x03, 0x5F, 0x00
        });
    }

    // IFKEY, IFKEYON and IFKEYOFF: opcode, 16 bit key mask, jump.
    std::string Key(unsigned char opcode, unsigned keys){
        return Decompile({opcode, static_cast<unsigned char>(keys & 0xFF), static_cast<unsigned char>(keys >> 8), 0x03, 0x5F, 0x00});
    }

}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpComparisons){
    const char* operators[] = {"==", "~=", ">", "<", ">=", "<="};
    for (unsigned char type = 0; type < 6; ++ type){
        BOOST_CHECK_MESSAGE(Has(Ifub(type), std::string("if (16 ") + operators[type] + " 5) then"), "type " << int(type));
    }
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpBitOperationsAreFunctionsThatCompareWithZero){
    // LuaJIT has no operators for bits, and a number is always true in Lua.
    BOOST_CHECK(Has(Ifub(6), "bit_and(16, 5) ~= 0"));
    BOOST_CHECK(Has(Ifub(7), "bit_xor(16, 5) ~= 0"));
    BOOST_CHECK(Has(Ifub(8), "bit_or(16, 5) ~= 0"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpBitTests){
    BOOST_CHECK(Has(Ifub(9), "get_bank_bit(0, 16, 5) == 1"));
    BOOST_CHECK(Has(Ifub(0xA), "get_bank_bit(0, 16, 5) == 0"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpUnknownOperatorIsAnError){
    // The exception tells the address and the operator, so the field can be found.
    try{
        Ifub(0xB);
        BOOST_ERROR("an unknown operator was accepted");
    }
    catch (const UnknownConditionalOperatorException& e){
        BOOST_CHECK(std::string(e.what()).find("11") != std::string::npos);
    }
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpVariablesComeFromTheBanks){
    // With a bank, the values are addresses of variables, not constants.
    const std::string with_bank = Ifub(0, 0x11);
    BOOST_CHECK(!Has(with_bank, "if (16 == 5)"));
    BOOST_CHECK(Has(with_bank, "if ("));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpSignedWordsAreNegative){
    // The values of IFSW are signed 16 bit: 65504 is -32.
    BOOST_CHECK(Has(Ifsw(2, 65504, 3), "if (-32 > 3) then"));
    BOOST_CHECK(Has(Ifsw(3, 5, 0xFFFF), "if (5 < -1) then"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpKeys){
    BOOST_CHECK(Has(Key(0x30, 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x31, 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x32, 16), "entity_manager:is_key_off(16)"));
}

BOOST_AUTO_TEST_CASE(TestFieldCondJumpInvalidKeysAreRemoved){
    // The keys 512 and 1024 are invalid: they are cleared when set, and only then (so that 32768 stays).
    BOOST_CHECK(Has(Key(0x31, 512 | 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x31, 1024 | 16), "entity_manager:is_key_on(16)"));
    BOOST_CHECK(Has(Key(0x31, 1024 | 512 | 1), "entity_manager:is_key_on(1)"));
    BOOST_CHECK(Has(Key(0x31, 32768), "entity_manager:is_key_on(32768)"));
    BOOST_CHECK(Has(Key(0x31, 32768 | 1024), "entity_manager:is_key_on(32768)"));
}
