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
#include "engine/ui/UiSprite.h"

namespace{

    struct Fixture{

        Fixture(): host(EngineHost::Get()){}

        void Frame(UiWidget& widget){
            host.timer->AddTime(0.1f);
            widget.Update();
            widget.Render();
        }

        EngineHost::Host& host;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestUiSprite, Fixture)

BOOST_AUTO_TEST_CASE(SpriteIsDrawnWhenVisible){
    UiSprite sprite("sprite_a");
    sprite.SetImage("system/blank.png");
    sprite.SetImage(Ogre::String("system/blank.png"));
    sprite.SetWidth(0, 100);
    sprite.SetHeight(0, 50);
    sprite.SetX(0, 10);
    Frame(sprite);
    sprite.SetVisible(true);
    Frame(sprite);
    BOOST_CHECK_EQUAL(sprite.GetFinalTranslate().x, 10.0f);
}

BOOST_AUTO_TEST_CASE(ImageRegionAndBlending){
    UiSprite sprite("sprite_b");
    sprite.SetVisible(true);
    sprite.SetImageRegion(0.25f, 0.25f, 0.75f, 0.75f);
    sprite.SetAdditive(true);
    sprite.SetAdditive(false);
    sprite.SetColours(1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 1);
    sprite.SetAlpha(0.5f);
    Frame(sprite);
}

BOOST_AUTO_TEST_CASE(RotatedAndScaledSpriteInsideAParent){
    UiWidget parent("sprite_parent");
    UiSprite* sprite = new UiSprite("child", "sprite_parent.child", &parent);
    parent.AddChild(sprite);
    parent.SetVisible(true);
    sprite->SetVisible(true);
    sprite->SetRotation(45);
    sprite->SetScale(Ogre::Vector2(2, 0.5f));
    sprite->SetWidth(0, 20);
    sprite->SetHeight(0, 20);
    sprite->SetOriginX(50, 0);
    sprite->SetOriginY(50, 0);
    sprite->SetScissorArea(0, 0, 0, 0, 0, 100, 0, 100);
    Frame(parent);
    Frame(parent);
    BOOST_CHECK_EQUAL(sprite->GetFinalRotation(), 45.0f);
}

BOOST_AUTO_TEST_SUITE_END()
