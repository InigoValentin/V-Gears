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
#include <sstream>
#include "installer/decompiler/Value.h"

namespace{

    ValuePtr Int(int32 v, bool is_signed = true){return new IntValue(v, is_signed);}
    ValuePtr Var(const std::string& n){return new VarValue(n);}
    ValuePtr Bin(ValuePtr l, const std::string& op, ValuePtr r){return new BinaryOpValue(l, r, op);}

}

BOOST_AUTO_TEST_CASE(TestValueIntegers){
    ValuePtr signed_value = Int(-5);
    BOOST_CHECK(signed_value->IsInteger());
    BOOST_CHECK(!signed_value->IsAddress());
    BOOST_CHECK(signed_value->IsSignedValue());
    BOOST_CHECK_EQUAL(signed_value->GetSigned(), -5);
    BOOST_CHECK_EQUAL(signed_value->GetString(), "-5");
    // The same bits, unsigned.
    ValuePtr unsigned_value = Int(-1, false);
    BOOST_CHECK_EQUAL(unsigned_value->GetString(), "4294967295");
    BOOST_CHECK_EQUAL(unsigned_value->GetUnsigned(), 0xFFFFFFFFu);
}

BOOST_AUTO_TEST_CASE(TestValueAddresses){
    ValuePtr address = new AddressValue(0x1A2B);
    BOOST_CHECK(address->IsAddress());
    BOOST_CHECK_EQUAL(address->GetString(), "0x1A2B");
    BOOST_CHECK_EQUAL(address->GetUnsigned(), 0x1A2Bu);
    BOOST_CHECK_THROW(address->GetSigned(), WrongTypeException);
    // Relative addresses give the base plus the offset, and print the offset.
    ValuePtr forward = new RelAddressValue(0x100, 0x20);
    BOOST_CHECK_EQUAL(forward->GetUnsigned(), 0x120u);
    BOOST_CHECK_EQUAL(forward->GetString(), "+0x20");
    ValuePtr backward = new RelAddressValue(0x100, -0x10);
    BOOST_CHECK_EQUAL(backward->GetUnsigned(), 0xF0u);
    BOOST_CHECK_EQUAL(backward->GetString(), "-0x10");
}

BOOST_AUTO_TEST_CASE(TestValueOtherKindsAreNotIntegers){
    ValuePtr var = Var("x");
    BOOST_CHECK(!var->IsInteger());
    BOOST_CHECK(!var->IsAddress());
    BOOST_CHECK_THROW(var->IsSignedValue(), WrongTypeException);
    BOOST_CHECK_THROW(var->GetSigned(), WrongTypeException);
    BOOST_CHECK_THROW(var->GetUnsigned(), WrongTypeException);
}

BOOST_AUTO_TEST_CASE(TestValueStringsAndVariables){
    BOOST_CHECK_EQUAL(ValuePtr(new StringValue("hi"))->GetString(), "\"hi\"");
    BOOST_CHECK_EQUAL(ValuePtr(new UnquotedStringValue("hi"))->GetString(), "hi");
    BOOST_CHECK_EQUAL(Var("var_1")->GetString(), "var_1");
    ValueList indexes = {Int(1), Var("i")};
    BOOST_CHECK_EQUAL(ValuePtr(new ArrayValue("a", indexes))->GetString(), "a[1][i]");
}

BOOST_AUTO_TEST_CASE(TestValueBinaryOperatorsAndPrecedence){
    BOOST_CHECK_EQUAL(Bin(Var("a"), "+", Var("b"))->GetString(), "a + b");
    // A lower precedence operand is put in parentheses, a higher one is not.
    BOOST_CHECK_EQUAL(Bin(Bin(Var("a"), "+", Var("b")), "*", Var("c"))->GetString(), "(a + b) * c");
    BOOST_CHECK_EQUAL(Bin(Var("a"), "+", Bin(Var("b"), "*", Var("c")))->GetString(), "a + b * c");
    BOOST_CHECK_EQUAL(Bin(Bin(Var("a"), "||", Var("b")), "&&", Var("c"))->GetString(), "(a || b) && c");
    BOOST_CHECK(Bin(Var("a"), "*", Var("b"))->GetPrecedence() < Bin(Var("a"), "+", Var("b"))->GetPrecedence());
    BOOST_CHECK(Bin(Var("a"), "&&", Var("b"))->GetPrecedence() < Bin(Var("a"), "||", Var("b"))->GetPrecedence());
    BOOST_CHECK(Bin(Var("a"), "==", Var("b"))->GetPrecedence() < Bin(Var("a"), "&", Var("b"))->GetPrecedence());
    BOOST_CHECK_EQUAL(Var("a")->GetPrecedence(), PRECEDENCE_NO);
}

BOOST_AUTO_TEST_CASE(TestValueNegationOfComparisons){
    const std::pair<const char*, const char*> pairs[] = {
        {"==", "!="}, {"!=", "=="}, {"<", ">="}, {"<=", ">"}, {">=", "<"}, {">", "<="}
    };
    for (const auto& p : pairs){
        BOOST_CHECK_EQUAL(Bin(Var("a"), p.first, Var("b"))->Negate()->GetString(), std::string("a ") + p.second + " b");
    }
}

BOOST_AUTO_TEST_CASE(TestValueNegationOfOtherThingsAddsANot){
    BOOST_CHECK_EQUAL(Var("a")->Negate()->GetString(), "!a");
    BOOST_CHECK_EQUAL(Bin(Var("a"), "+", Var("b"))->Negate()->GetString(), "!(a + b)");
    BOOST_CHECK_EQUAL(Bin(Var("a"), "&&", Var("b"))->Negate()->GetString(), "!(a && b)");
}

BOOST_AUTO_TEST_CASE(TestValueDoubleNegationGivesTheOriginal){
    ValuePtr a = Var("a");
    BOOST_CHECK(a->Negate()->Negate() == a);
}

BOOST_AUTO_TEST_CASE(TestValueUnaryOperators){
    BOOST_CHECK_EQUAL(ValuePtr(new UnaryOpValue(Var("a"), "-", false))->GetString(), "-a");
    BOOST_CHECK_EQUAL(ValuePtr(new UnaryOpValue(Var("a"), "++", true))->GetString(), "a++");
    BOOST_CHECK_EQUAL(ValuePtr(new UnaryOpValue(Bin(Var("a"), "+", Var("b")), "-", false))->GetString(), "-(a + b)");
}

BOOST_AUTO_TEST_CASE(TestValueCalls){
    BOOST_CHECK_EQUAL(ValuePtr(new CallValue("f", ValueList()))->GetString(), "f()");
    ValueList args = {Int(1), Var("x"), Bin(Var("a"), "+", Int(2))};
    BOOST_CHECK_EQUAL(ValuePtr(new CallValue("f", args))->GetString(), "f(1, x, a + 2)");
}

BOOST_AUTO_TEST_CASE(TestValueDupWritesTheAssignmentAndGivesATemporary){
    std::stringstream out;
    ValuePtr original = Bin(Var("a"), "+", Int(1));
    ValuePtr copy = original->Dup(out);
    const std::string temp = copy->GetString();
    BOOST_CHECK_EQUAL(temp.substr(0, 4), "temp");
    BOOST_CHECK_EQUAL(out.str(), temp + " = a + 1;");
    // Duplicating a temporary gives the same temporary and writes nothing.
    std::stringstream again;
    BOOST_CHECK(copy->Dup(again) == copy);
    BOOST_CHECK(again.str().empty());
    // Two duplicates have different names.
    std::stringstream other;
    BOOST_CHECK(original->Dup(other)->GetString() != temp);
}

BOOST_AUTO_TEST_CASE(TestValueDupOfIntegersIsACopy){
    std::stringstream out;
    ValuePtr copy = Int(7)->Dup(out);
    BOOST_CHECK(out.str().empty());
    BOOST_CHECK_EQUAL(copy->GetString(), "7");
    ValuePtr address = new AddressValue(0x10);
    BOOST_CHECK(address->Dup(out)->IsAddress());
}
