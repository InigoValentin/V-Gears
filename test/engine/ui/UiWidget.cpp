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
#include "engine/ui/UiAnimation.h"
#include "engine/ui/UiWidget.h"

namespace{

    // Widgets of a screen of 1280x720 pixels, so one unit of the scripts is one pixel.
    struct Fixture{

        Fixture(){EngineHost::Get();}

        UiKeyFrameFloat Frame(const float time, const float value){
            UiKeyFrameFloat frame;
            frame.time = time;
            frame.value = value;
            return frame;
        }

        UiKeyFrameVector2 Frame(const float time, const float x, const float y){
            UiKeyFrameVector2 frame;
            frame.time = time;
            frame.value = Ogre::Vector2(x, y);
            return frame;
        }

        void Tick(UiWidget& widget, const float seconds = 0.1f){
            EngineHost::Get().timer->AddTime(seconds);
            widget.Update();
        }
    };

}

BOOST_FIXTURE_TEST_SUITE(TestUiWidget, Fixture)

BOOST_AUTO_TEST_CASE(StartsHiddenAndTheSizeOfTheScreen){
    // The screen of the UI is the 4:3 area of the 1280x720 window.
    UiWidget widget("w");
    BOOST_CHECK_EQUAL(widget.GetName(), "w");
    BOOST_CHECK(!widget.IsVisible());
    BOOST_CHECK_EQUAL(widget.GetFinalSize(), Ogre::Vector2(960, 720));
    BOOST_CHECK_EQUAL(widget.GetFinalScale(), Ogre::Vector2(1, 1));
    BOOST_CHECK(widget.GetCurrentAnimationName().empty());
    widget.SetVisible(true);
    BOOST_CHECK(widget.IsVisible());
}

BOOST_AUTO_TEST_CASE(HiddenWidgetsDoNotUpdate){
    UiWidget widget("w");
    widget.SetX(0, 10);
    Tick(widget);
    BOOST_CHECK_EQUAL(widget.GetFinalTranslate().x, 0.0f);
    widget.SetVisible(true);
    Tick(widget);
    BOOST_CHECK_EQUAL(widget.GetFinalTranslate().x, 10.0f);
}

BOOST_AUTO_TEST_CASE(PositionIsPercentOfTheAreaPlusPixels){
    UiWidget widget("w");
    widget.SetVisible(true);
    widget.SetX(50, 10);
    widget.SetY(25, 20);
    widget.SetZ(3);
    Tick(widget);
    BOOST_CHECK_EQUAL(widget.GetFinalTranslate(), Ogre::Vector2(490, 200));
    BOOST_CHECK_EQUAL(widget.GetFinalZ(), 3.0f);
    float percent, pixels;
    widget.GetY(percent, pixels);
    BOOST_CHECK_EQUAL(percent, 25.0f);
    BOOST_CHECK_EQUAL(pixels, 20.0f);
}

BOOST_AUTO_TEST_CASE(AlignmentMovesTheOriginOfTheArea){
    UiWidget widget("w");
    widget.SetVisible(true);
    widget.SetAlign(UiWidget::RIGHT);
    widget.SetVerticalAlign(UiWidget::BOTTOM);
    Tick(widget);
    BOOST_CHECK_EQUAL(widget.GetFinalTranslate(), Ogre::Vector2(960, 720));
    widget.SetAlign(UiWidget::CENTER);
    widget.SetVerticalAlign(UiWidget::MIDDLE);
    widget.SetUpdateTransformation();
    Tick(widget);
    BOOST_CHECK_EQUAL(widget.GetFinalTranslate(), Ogre::Vector2(480, 360));
}

BOOST_AUTO_TEST_CASE(SizeAndOriginUseScaleAndPercent){
    UiWidget widget("w");
    widget.SetVisible(true);
    widget.SetWidth(50, 100);
    widget.SetHeight(10, 8);
    widget.SetScale(Ogre::Vector2(2, 2));
    widget.SetOriginX(50, 4);
    widget.SetOriginY(0, 6);
    widget.SetRotation(30);
    Tick(widget);
    // 50% of 960 scaled by 2, plus 100 pixels scaled by 2.
    BOOST_CHECK_CLOSE(widget.GetFinalSize().x, 960.0f + 200.0f, 0.001f);
    BOOST_CHECK_CLOSE(widget.GetFinalSize().y, 72.0f * 2 + 16.0f, 0.001f);
    BOOST_CHECK_CLOSE(widget.GetFinalOrigin().x, widget.GetFinalSize().x * 0.5f + 8.0f, 0.001f);
    BOOST_CHECK_CLOSE(widget.GetFinalOrigin().y, 12.0f, 0.001f);
    BOOST_CHECK_EQUAL(widget.GetFinalRotation(), 30.0f);
    float percent, pixels;
    widget.GetWidth(percent, pixels);
    BOOST_CHECK_EQUAL(percent, 50.0f);
    BOOST_CHECK_EQUAL(pixels, 100.0f);
    widget.GetHeight(percent, pixels);
    BOOST_CHECK_EQUAL(percent, 10.0f);
    BOOST_CHECK_EQUAL(pixels, 8.0f);
}

BOOST_AUTO_TEST_CASE(ScriptSizesAreInPixels){
    UiWidget widget("w");
    widget.ScriptSetWidth(30);
    widget.ScriptSetHeight(40);
    BOOST_CHECK_EQUAL(widget.ScriptGetWidth(), 30.0f);
    BOOST_CHECK_EQUAL(widget.ScriptGetHeight(), 40.0f);
}

BOOST_AUTO_TEST_CASE(ChildrenInheritTheTransformationOfTheParent){
    UiWidget parent("parent");
    UiWidget* child = new UiWidget("child", "parent.child", &parent);
    parent.AddChild(child);
    parent.SetVisible(true);
    child->SetVisible(true);
    parent.SetX(0, 100);
    parent.SetY(0, 50);
    parent.SetZ(2);
    parent.SetScale(Ogre::Vector2(2, 2));
    parent.SetRotation(10);
    child->SetX(0, 10);
    child->SetZ(1);
    Tick(parent);
    BOOST_CHECK_EQUAL(parent.GetNumberOfChildren(), 1u);
    BOOST_CHECK(parent.GetChild("child") == child);
    BOOST_CHECK(parent.GetChild(0u) == child);
    BOOST_CHECK(parent.GetChild("other") == nullptr);
    BOOST_CHECK(parent.GetChild(5u) == nullptr);
    BOOST_CHECK_EQUAL(child->GetFinalZ(), 3.0f);
    BOOST_CHECK_EQUAL(child->GetFinalScale(), Ogre::Vector2(2, 2));
    BOOST_CHECK_EQUAL(child->GetFinalRotation(), 10.0f);
    // The child is moved by the scale of the parent and turned with it.
    BOOST_CHECK(child->GetFinalTranslate().x > 100.0f);
}

BOOST_AUTO_TEST_CASE(ScissorOfTheWidgetAndTheParentAreCombined){
    UiWidget parent("parent");
    UiWidget* child = new UiWidget("child", "parent.child", &parent);
    parent.AddChild(child);
    parent.SetVisible(true);
    child->SetVisible(true);
    bool scissor = true;
    parent.GetFinalScissor(scissor);
    BOOST_CHECK(!scissor);
    parent.SetScissorArea(0, 100, 0, 100, 0, 600, 0, 500);
    Tick(parent);
    const Ogre::Vector4 area = parent.GetFinalScissor(scissor);
    BOOST_CHECK(scissor);
    // Top, bottom, left and right.
    BOOST_CHECK_EQUAL(area, Ogre::Vector4(100, 500, 100, 600));
    // The child has no area of its own and takes the one of the parent.
    child->GetFinalScissor(scissor);
    BOOST_CHECK(scissor);
    BOOST_CHECK_EQUAL(child->GetFinalScissor(scissor), area);
    child->SetGlobalScissor(false);
    Tick(parent);
    // With its own area (rotated) it is limited to what both show.
    child->SetGlobalScissor(true);
    child->SetRotation(90);
    child->SetScissorArea(0, 0, 0, 0, 0, 1000, 0, 1000);
    Tick(parent);
    child->GetFinalScissor(scissor);
    BOOST_CHECK(scissor);
}

BOOST_AUTO_TEST_CASE(ColoursAndFlags){
    UiWidget widget("w");
    widget.SetColour(0.5f, 0.25f, 0.125f);
    widget.SetColours(1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 1);
    widget.SetAlpha(0.5f);
    widget.SetWindowBackground(true);
    BOOST_CHECK(widget.IsWindowBackground());
    // These are for the widgets that have text, images or sprites.
    widget.SetText("text");
    widget.SetImage("image");
    widget.SetImageRegion(0, 0, 1, 1);
    widget.SetAdditive(true);
}

BOOST_AUTO_TEST_CASE(ResizeUpdatesTheChildren){
    UiWidget parent("parent");
    parent.AddChild(new UiWidget("child", "parent.child", &parent));
    parent.OnResize();
    parent.SetVisible(true);
    parent.Render();
    Tick(parent);
    BOOST_CHECK_EQUAL(parent.GetFinalSize(), Ogre::Vector2(960, 720));
    parent.RemoveAllChildren();
    BOOST_CHECK_EQUAL(parent.GetNumberOfChildren(), 0u);
}

BOOST_AUTO_TEST_CASE(AnimationChangesTheWidgetAsTimePasses){
    UiWidget widget("w");
    widget.SetVisible(true);
    UiAnimation* animation = new UiAnimation("slide", &widget);
    animation->SetLength(1.0f);
    animation->AddXKeyFrame(Frame(0, 0, 0));
    animation->AddXKeyFrame(Frame(1, 0, 100));
    animation->AddYKeyFrame(Frame(0, 0, 0));
    animation->AddYKeyFrame(Frame(1, 0, 50));
    animation->AddWidthKeyFrame(Frame(0, 0, 10));
    animation->AddHeightKeyFrame(Frame(0, 0, 10));
    animation->AddScaleKeyFrame(Frame(0, 1, 1));
    animation->AddScaleKeyFrame(Frame(1, 2, 2));
    animation->AddRotationKeyFrame(Frame(0, 0));
    animation->AddRotationKeyFrame(Frame(1, 90));
    animation->AddAlphaKeyFrame(Frame(0, 1));
    animation->AddAlphaKeyFrame(Frame(1, 0));
    animation->AddScissorKeyFrame(Frame(0, 0, 0), Frame(0, 0, 0), Frame(0, 0, 100), Frame(0, 0, 100));
    widget.AddAnimation(animation);
    BOOST_CHECK_EQUAL(animation->GetName(), "slide");
    BOOST_CHECK_EQUAL(animation->GetLength(), 1.0f);

    widget.ScriptPlayAnimationStop("slide");
    BOOST_CHECK_EQUAL(widget.GetCurrentAnimationName(), "slide");
    BOOST_CHECK(widget.GetAnimationState() == UiAnimation::ONCE);
    Tick(widget, 0.5f);
    BOOST_CHECK_CLOSE(animation->GetTime(), 0.5f, 0.001f);
    BOOST_CHECK_CLOSE(widget.GetFinalTranslate().x, 50.0f, 0.1f);
    BOOST_CHECK_CLOSE(widget.GetFinalScale().x, 1.5f, 0.1f);
    BOOST_CHECK_CLOSE(widget.GetFinalRotation(), 45.0f, 0.1f);
    // The animation that ends stays at its last frame and stops.
    Tick(widget, 0.6f);
    BOOST_CHECK_CLOSE(widget.GetFinalTranslate().x, 100.0f, 0.1f);
    BOOST_CHECK(widget.GetCurrentAnimationName().empty());
}

BOOST_AUTO_TEST_CASE(DefaultAnimationLoops){
    UiWidget widget("w");
    widget.SetVisible(true);
    UiAnimation* animation = new UiAnimation("loop", &widget);
    animation->SetLength(1.0f);
    animation->AddXKeyFrame(Frame(0, 0, 0));
    animation->AddXKeyFrame(Frame(1, 0, 100));
    widget.AddAnimation(animation);
    widget.ScriptSetDefaultAnimation("loop");
    Tick(widget, 0.1f);
    BOOST_CHECK_EQUAL(widget.GetCurrentAnimationName(), "loop");
    // Past the end it starts again instead of stopping, keeping what went over the end of the loop.
    Tick(widget, 0.95f);
    BOOST_CHECK_EQUAL(widget.GetCurrentAnimationName(), "loop");
    BOOST_CHECK_CLOSE(animation->GetTime(), 0.05f + 0.9f, 0.1f);
}

BOOST_AUTO_TEST_CASE(AnimationOfARangeAndUnknownAnimation){
    UiWidget widget("w");
    UiAnimation* animation = new UiAnimation("part", &widget);
    animation->SetLength(2.0f);
    widget.AddAnimation(animation);
    widget.ScriptPlayAnimation("part", 0.5f, 1.5f);
    BOOST_CHECK_EQUAL(animation->GetTime(), 0.5f);
    widget.ScriptPlayAnimationStop("part", 0.5f, 1.5f);
    widget.ScriptPlayAnimation("part");
    widget.ScriptPlayAnimation("missing");
    BOOST_CHECK(widget.GetCurrentAnimationName().empty());
    BOOST_CHECK(widget.GetAnimationState() == UiAnimation::ONCE);
}

BOOST_AUTO_TEST_SUITE_END()
