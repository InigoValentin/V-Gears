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
#include "engine/config/ConfigVar.h"

namespace{

    // A variable registers itself in a global list that points to it, so the ones of the tests are never deleted.
    ConfigVar& Make(const std::string& name, const std::string& value){
        return *new ConfigVar(name, "A variable of a test", value);
    }

}

BOOST_AUTO_TEST_CASE(TestConfigVarKeepsItsNameDescriptionAndDefault){
    ConfigVar& var = Make("test_var_one", "42");
    BOOST_CHECK_EQUAL(var.GetName(), "test_var_one");
    BOOST_CHECK_EQUAL(var.GetDescription(), "A variable of a test");
    BOOST_CHECK_EQUAL(var.GetDefaultValue(), "42");
}

BOOST_AUTO_TEST_CASE(TestConfigVarValueIsAvailableAsEveryType){
    ConfigVar& number = Make("test_var_number", "42");
    BOOST_CHECK_EQUAL(number.GetI(), 42);
    BOOST_CHECK_CLOSE(number.GetF(), 42.0f, 0.001);
    BOOST_CHECK_EQUAL(number.GetS(), "42");
    ConfigVar& real = Make("test_var_real", "2.5");
    BOOST_CHECK_CLOSE(real.GetF(), 2.5f, 0.001);
    ConfigVar& yes = Make("test_var_yes", "true");
    BOOST_CHECK(yes.GetB());
    ConfigVar& no = Make("test_var_no", "false");
    BOOST_CHECK(!no.GetB());
    BOOST_CHECK(Make("test_var_on", "on").GetB());
    BOOST_CHECK(Make("test_var_one_as_bool", "1").GetB());
}

BOOST_AUTO_TEST_CASE(TestConfigVarTextThatIsNotANumberIsZero){
    ConfigVar& text = Make("test_var_text", "hello");
    BOOST_CHECK_EQUAL(text.GetI(), 0);
    BOOST_CHECK_EQUAL(text.GetF(), 0.0f);
    BOOST_CHECK(!text.GetB());
    BOOST_CHECK_EQUAL(text.GetS(), "hello");
}

BOOST_AUTO_TEST_CASE(TestConfigVarChangesWithItsText){
    ConfigVar& var = Make("test_var_changes", "1");
    var.SetS("7");
    BOOST_CHECK_EQUAL(var.GetI(), 7);
    BOOST_CHECK_EQUAL(var.GetS(), "7");
    var.SetS("false");
    BOOST_CHECK(!var.GetB());
    var.SetF(3.5f);
    BOOST_CHECK_CLOSE(var.GetF(), 3.5f, 0.001);
    BOOST_CHECK_EQUAL(var.GetI(), 3);
    // The default value stays.
    BOOST_CHECK_EQUAL(var.GetDefaultValue(), "1");
}

BOOST_AUTO_TEST_CASE(TestConfigVarNegativeNumbers){
    ConfigVar& var = Make("test_var_negative", "-5");
    BOOST_CHECK_EQUAL(var.GetI(), -5);
    BOOST_CHECK_CLOSE(var.GetF(), -5.0f, 0.001);
}
