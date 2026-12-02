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
#include "installer/decompiler/DecompilerException.h"
#include "installer/decompiler/LuaLanguage.h"

BOOST_AUTO_TEST_CASE(TestDecompilerExceptionsAreDecompilerExceptions){
    // The installers catch DecompilerException to report one script and go on with the next ones.
    BOOST_CHECK_THROW(throw UnknownOpcodeException(1, 2), DecompilerException);
    BOOST_CHECK_THROW(throw UnknownSubOpcodeException(1, 2), DecompilerException);
    BOOST_CHECK_THROW(throw UnknownSubOpcodeException(1, 2), UnknownOpcodeException);
    BOOST_CHECK_THROW(throw UnknownJumpTypeException(1, 2), DecompilerException);
    BOOST_CHECK_THROW(throw UnknownConditionalOperatorException(1, 2), DecompilerException);
    BOOST_CHECK_THROW(throw UnknownOpcodeParameterException("x"), DecompilerException);
    BOOST_CHECK_THROW(throw WrongTypeException(), DecompilerException);
    BOOST_CHECK_THROW(throw NotImplementedException(), DecompilerException);
    BOOST_CHECK_THROW(throw ScriptHeaderInvalidException(), DecompilerException);
    BOOST_CHECK_THROW(throw UnknownBankException(), DecompilerException);
}

BOOST_AUTO_TEST_CASE(TestDecompilerExceptionMessagesTellWhereTheProblemIs){
    BOOST_CHECK_EQUAL(
      std::string(UnknownOpcodeException(0x1234, 0xAB).what()), "Unknown Opcode (address: 0x00001234, opcode: 0x00ab)"
    );
    BOOST_CHECK_EQUAL(
      std::string(UnknownSubOpcodeException(0x10, 0x301).what()), "Unknown SubOpcode (address: 0x00000010, opcode: 0x0301)"
    );
    BOOST_CHECK_EQUAL(
      std::string(UnknownConditionalOperatorException(104, 11).what()), "Unknown conditional operator: 11 at address 104"
    );
    BOOST_CHECK_EQUAL(std::string(UnknownJumpTypeException(7, 3).what()), "Unknown jump type: 3 at address 7");
    BOOST_CHECK_EQUAL(std::string(UnknownOpcodeParameterException("Q").what()), "Unknown opcode parameter string: Q");
}

BOOST_AUTO_TEST_CASE(TestLuaLanguageKeywords){
    LuaLanguage lua;
    BOOST_CHECK_EQUAL(lua.LoopBreak(), "break");
    BOOST_CHECK_EQUAL(lua.DoLoopHeader(), "repeat");
    BOOST_CHECK_EQUAL(lua.Else(), "else");
    BOOST_CHECK_EQUAL(lua.LineTerminator(), "");
    // Lua has no continue.
    BOOST_CHECK(lua.LoopContinue().find("--") == 0);
}

BOOST_AUTO_TEST_CASE(TestLuaLanguageLabelsAndGotosUseTheSameName){
    LuaLanguage lua;
    BOOST_CHECK_EQUAL(lua.Label(0x208), "::label_0x208::");
    BOOST_CHECK_EQUAL(lua.Goto(0x208), "goto label_0x208");
    BOOST_CHECK_EQUAL(lua.Label(0xABC), "::label_0xABC::");
    BOOST_CHECK_EQUAL(lua.Goto(0xABC), "goto label_0xABC");
}

BOOST_AUTO_TEST_CASE(TestLuaLanguageConditionsAreInParentheses){
    // The condition goes between the two halves.
    LuaLanguage lua;
    BOOST_CHECK_EQUAL(lua.If(true) + "x" + lua.If(false), "if (x) then");
    BOOST_CHECK_EQUAL(lua.WhileHeader(true) + "x" + lua.WhileHeader(false), "while (x) do");
    BOOST_CHECK_EQUAL(lua.DoLoopFooter(true) + "x" + lua.DoLoopFooter(false), "until (x)");
}

BOOST_AUTO_TEST_CASE(TestLuaLanguageBlocks){
    LuaLanguage lua;
    // A block that goes to a final else has no end of its own, the other ones close with end. Lua has no start of
    // blocks.
    BOOST_CHECK_EQUAL(lua.EndBlock(LuaLanguage::TO_ELSE_BLOCK), "");
    BOOST_CHECK_EQUAL(lua.StartBlock(LuaLanguage::TO_ELSE_BLOCK), "");
}
