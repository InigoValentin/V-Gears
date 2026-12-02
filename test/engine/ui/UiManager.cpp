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
#include "EngineHost.h"
#include "engine/ui/UiFont.h"
#include "engine/ui/UiManager.h"
#include "engine/ui/UiWidget.h"

namespace{

    UiManager& Ui(){return *EngineHost::Get().ui;}

}

BOOST_AUTO_TEST_CASE(TestUiManagerFindsFontsByNameAndLanguage){
    Ui().AddFont(new UiFont("lang_font", "french"));
    BOOST_CHECK(Ui().GetFont("test") != nullptr);
    BOOST_CHECK(Ui().GetFont("nothing") == nullptr);
    // The language of the text handler is empty in the tests, so a font for French is not for it.
    BOOST_CHECK(Ui().GetFont("lang_font") == nullptr);
    EngineHost::Get().texts->SetLanguage("French");
    BOOST_CHECK(Ui().GetFont("lang_font") != nullptr);
    EngineHost::Get().texts->SetLanguage("");
}

BOOST_AUTO_TEST_CASE(TestUiManagerFindsWidgetsByPath){
    EngineHost::Get();      // The widgets need the engine.
    UiWidget* root = new UiWidget("um_root");
    UiWidget* child = new UiWidget("child", "um_root.child", root);
    root->AddChild(child);
    child->AddChild(new UiWidget("leaf", "um_root.child.leaf", child));
    Ui().AddWidget(root);
    BOOST_CHECK(Ui().GetWidget("um_root") == root);
    BOOST_CHECK(Ui().GetWidget("um_root.child") == child);
    BOOST_CHECK(Ui().GetWidget("um_root.child.leaf") != nullptr);
    BOOST_CHECK(Ui().GetWidget("um_root.nothing") == nullptr);
    BOOST_CHECK(Ui().GetWidget("nothing") == nullptr);
    BOOST_CHECK(Ui().GetWidget("") == nullptr);
    BOOST_CHECK(Ui().ScriptGetWidget("um_root.child") == child);
}

BOOST_AUTO_TEST_CASE(TestUiManagerWindowColoursReachTheWindowBackgrounds){
    EngineHost::Get();      // The widgets need the engine.
    UiWidget* root = new UiWidget("um_colours");
    UiWidget* background = new UiWidget("bg", "um_colours.bg", root);
    background->SetWindowBackground(true);
    root->AddChild(background);
    Ui().AddWidget(root);
    Ui().ApplyWindowColours(nullptr);
    Ui().SetWindowColours(1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 0);
    Ui().ApplyWindowColours(root);
}

BOOST_AUTO_TEST_CASE(TestUiManagerUpdatesResizesAndDrawsTheWidgets){
    UiWidget* root = new UiWidget("um_update");
    root->SetVisible(true);
    root->SetX(0, 7);
    Ui().AddWidget(root);
    EngineHost::Get().timer->AddTime(0.1f);
    Manager& manager = Ui();
    manager.SetFieldModule();
    manager.Update();
    manager.SetBattleModule();
    manager.Update();
    manager.SetWorldModule();
    manager.Update();
    manager.SetFieldModule();
    BOOST_CHECK_EQUAL(root->GetFinalTranslate().x, 7.0f);
    Ui().OnResize();
    bool repeat = false;
    Ui().renderQueueEnded(Ogre::RENDER_QUEUE_OVERLAY, "", repeat);
    Ui().renderQueueEnded(Ogre::RENDER_QUEUE_MAIN, "", repeat);
    bool skip = false;
    Ui().renderQueueStarted(Ogre::RENDER_QUEUE_OVERLAY, "", skip);
    manager.Clear(Manager::FIELD);
    manager.Clear(Manager::BATTLE);
    manager.Clear(Manager::WORLD);
}
