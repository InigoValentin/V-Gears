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
#include <tinyxml.h>
#include "EngineHost.h"
#include "TempFile.h"
#include "engine/ui/UiManager.h"
#include "engine/ui/UiTextArea.h"
#include "engine/ui/UiWidget.h"
#include "engine/xml/XmlScreenFile.h"

namespace{

    // Loads a screen from the text of its file, and runs the update of the widgets once.
    UiWidget* Load(const std::string& xml, const std::string& name){
        EngineHost::Get();
        TempFile file(xml);
        XmlScreenFile screen(file.Path());
        screen.LoadScreen();
        UiWidget* widget = UiManager::getSingleton().GetWidget(name);
        if (widget != nullptr){
            EngineHost::Get().timer->AddTime(0.1f);
            widget->Update();
        }
        return widget;
    }

}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileLoadsNestedWidgetsWithTheirProperties){
    UiWidget* screen = Load(
      "<screen name=\"xs_a\" visible=\"true\">"
      "<widget name=\"box\" x=\"50%10\" y=\"20\" width=\"25%\" height=\"100\" visible=\"true\" align=\"right\" valign=\"middle\""
      " origin_x=\"10%\" origin_y=\"4\" scale=\"2 2\" rotation=\"15\" alpha=\"0.5\" colour=\"1 0 0\">"
      "<widget name=\"inner\" x=\"5\" visible=\"true\"/>"
      "</widget>"
      "</screen>", "xs_a"
    );
    BOOST_REQUIRE(screen != nullptr);
    BOOST_CHECK(screen->IsVisible());
    UiWidget* box = UiManager::getSingleton().GetWidget("xs_a.box");
    BOOST_REQUIRE(box != nullptr);
    BOOST_CHECK(box->IsVisible());
    BOOST_CHECK_EQUAL(box->GetFinalScale(), Ogre::Vector2(2, 2));
    BOOST_CHECK_EQUAL(box->GetFinalRotation(), 15.0f);
    float percent, pixels;
    box->GetWidth(percent, pixels);
    BOOST_CHECK_EQUAL(percent, 25.0f);
    box->GetY(percent, pixels);
    BOOST_CHECK_EQUAL(pixels, 20.0f);
    BOOST_CHECK(UiManager::getSingleton().GetWidget("xs_a.box.inner") != nullptr);
    BOOST_CHECK(UiManager::getSingleton().GetWidget("xs_a.box.missing") == nullptr);
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileHiddenByDefaultAndIgnoresWidgetsWithoutName){
    UiWidget* screen = Load("<screen name=\"xs_b\"><widget x=\"3\"/><widget name=\"w\"/></screen>", "xs_b");
    BOOST_REQUIRE(screen != nullptr);
    BOOST_CHECK(!screen->IsVisible());
    BOOST_CHECK_EQUAL(screen->GetNumberOfChildren(), 1u);
    BOOST_CHECK(!screen->GetChild("w")->IsVisible());
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileColoursAcceptFewerThanFourValues){
    UiWidget* screen = Load(
      "<screen name=\"xs_c\"><widget name=\"w\" colours=\"1 0 0, 0 1 0\"/></screen>", "xs_c"
    );
    BOOST_REQUIRE(screen != nullptr);
    BOOST_CHECK(screen->GetChild("w") != nullptr);
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileScissorAreaOfTheWidget){
    UiWidget* screen = Load(
      "<screen name=\"xs_d\" visible=\"true\"><widget name=\"w\" visible=\"true\" scissor_area=\"0%10 0%20 0%300 0%400\"/>"
      "<widget name=\"bad\" scissor_area=\"1 2\"/></screen>", "xs_d"
    );
    BOOST_REQUIRE(screen != nullptr);
    bool scissor = false;
    const Ogre::Vector4 area = screen->GetChild("w")->GetFinalScissor(scissor);
    BOOST_CHECK(scissor);
    BOOST_CHECK_EQUAL(area, Ogre::Vector4(20, 400, 10, 300));
    screen->GetChild("bad")->GetFinalScissor(scissor);
    BOOST_CHECK(!scissor);
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileSpritesAndTextAreas){
    UiWidget* screen = Load(
      "<screen name=\"xs_e\" visible=\"true\">"
      "<sprite name=\"s\" image=\"system/blank.png\" visible=\"true\"/>"
      "<text_area name=\"t\" font=\"test\" text_align=\"center\" padding=\"1 2 3 4\" visible=\"true\"/>"
      "<text_area name=\"u\" font=\"nofont\" text_align=\"right\"/>"
      "</screen>", "xs_e"
    );
    BOOST_REQUIRE(screen != nullptr);
    BOOST_CHECK(screen->GetChild("s") != nullptr);
    BOOST_CHECK(dynamic_cast<UiTextArea*>(screen->GetChild("t")) != nullptr);
    BOOST_CHECK(dynamic_cast<UiTextArea*>(screen->GetChild("u")) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFilePrototypesAreExpanded){
    EngineHost::Get();
    static TiXmlDocument prototype;
    prototype.Parse("<prototype><widget name=\"from_prototype\" visible=\"true\"/></prototype>");
    UiManager::getSingleton().AddPrototype("proto_a", prototype.RootElement());
    UiWidget* screen = Load(
      "<screen name=\"xs_f\"><prototype name=\"proto_a\"/><prototype name=\"unknown\"/><prototype/></screen>", "xs_f"
    );
    BOOST_REQUIRE(screen != nullptr);
    BOOST_CHECK(screen->GetChild("from_prototype") != nullptr);
    BOOST_CHECK_EQUAL(screen->GetNumberOfChildren(), 1u);
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileWindowBackgroundTakesTheWindowColours){
    EngineHost::Get();
    UiManager::getSingleton().SetWindowColours(1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 0);
    UiWidget* screen = Load(
      "<screen name=\"xs_g\"><widget name=\"w\" window_background=\"true\"/></screen>", "xs_g"
    );
    BOOST_REQUIRE(screen != nullptr);
    BOOST_CHECK(screen->GetChild("w")->IsWindowBackground());
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileAnimationsAreAddedToTheWidget){
    UiWidget* screen = Load(
      "<screen name=\"xs_h\" visible=\"true\">"
      "<animation name=\"move\" length=\"2\" x=\"0:0%0, 50%:0%100, 100%:0%200\" y=\"0:0, 100%:50\" width=\"0:0%10\" height=\"0:0%10\""
      " scale=\"0:1 1, 100%:2 2\" rotation=\"0:0, 100%:90\" alpha=\"0:1, 100%:0\" scissor_area=\"0:0 0 0 0, 100%:10 10 10 10\"/>"
      "<animation length=\"1\"/></screen>", "xs_h"
    );
    BOOST_REQUIRE(screen != nullptr);
    screen->ScriptPlayAnimationStop("move");
    BOOST_CHECK_EQUAL(screen->GetCurrentAnimationName(), "move");
    // Halfway through, the position is the one of the second key frame.
    EngineHost::Get().timer->AddTime(1.0f);
    screen->Update();
    BOOST_CHECK_CLOSE(screen->GetFinalTranslate().x, 100.0f, 0.5f);
}

BOOST_AUTO_TEST_CASE(TestXmlScreenFileInvalidFilesLoadNothing){
    EngineHost::Get();
    {
        TempFile wrong_root("<other name=\"xs_i\"/>");
        XmlScreenFile screen(wrong_root.Path());
        screen.LoadScreen();
    }
    BOOST_CHECK(UiManager::getSingleton().GetWidget("xs_i") == nullptr);
    XmlScreenFile missing("/nonexistent/screen.xml");
    missing.LoadScreen();
}
