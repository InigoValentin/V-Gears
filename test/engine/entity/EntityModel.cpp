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
#include "engine/entity/EntityManager.h"
#include "engine/entity/EntityModel.h"

namespace{

    // A model entity in the field, with the mesh of the tests (one part, no skeleton).
    struct Fixture{

        Fixture(): host(EngineHost::Get()){
            host.entities->ClearField();
            host.entities->AddEntity("Model", "model.mesh", Ogre::Vector3(0, 0, 0), Ogre::Degree(0), 1);
            model = dynamic_cast<EntityModel*>(host.entities->GetEntity("Model"));
        }

        ~Fixture(){host.entities->ClearField();}

        void Frames(const int count, const float seconds = 0.1f){
            for (int i = 0; i < count; ++ i){
                host.timer->AddTime(seconds);
                model->Update();
            }
        }

        EngineHost::Host& host;
        EntityModel* model = nullptr;
    };

}

BOOST_FIXTURE_TEST_SUITE(TestEntityModel, Fixture)

BOOST_AUTO_TEST_CASE(ModelIsCreatedHiddenAndCanBeShown){
    BOOST_REQUIRE(model != nullptr);
    BOOST_REQUIRE(model->GetModel() != nullptr);
    model->SetVisible(true);
    BOOST_CHECK(model->IsVisible());
    model->SetVisible(false);
    BOOST_CHECK(!model->IsVisible());
}

BOOST_AUTO_TEST_CASE(ModelWithoutSkeletonHasNoAnimations){
    BOOST_CHECK_EQUAL(model->GetAnimationCount(), 0u);
    BOOST_CHECK(!model->HasAnimation("walk"));
    BOOST_CHECK_EQUAL(model->GetAnimationLength("walk"), 0.0f);
    BOOST_CHECK_EQUAL(model->GetAnimationName(0), "");
    model->PlayAnimation("walk", Entity::REQUESTED_ANIMATION, Entity::PLAY_ONCE, 0, -1);
    model->PlayAnimationContinue("walk");
    model->PlayAnimationPaused("walk");
    model->UnfreezeAnimation();
    model->StopAnimation();
    Frames(3);
}

BOOST_AUTO_TEST_CASE(AppearanceCanBeChanged){
    model->ScriptSetBlend(Entity::BLEND_ADDITIVE);
    model->ScriptSetBlend(Entity::BLEND_ALPHA);
    model->ScriptSetBlend(Entity::BLEND_NORMAL);
    model->ScriptSetAlpha(0.5f);
    model->ScriptSetTint(1.0f, 0.5f, 0.25f);
    model->ScriptSetTransparent(true);
    model->ScriptSetTransparent(false);
    model->ScriptSetTexture("system/blank.png");
    model->ScriptSetColourOffset(10, -10, 255);
    model->ScriptSetShine(true);
    Frames(5);
    model->ScriptSetShine(false);
    Frames(2);
}

BOOST_AUTO_TEST_CASE(ColourFadeRunsAndWakesTheScripts){
    model->ScriptSetColourFade(0, 0, 0, 100, 100, 100, 10, 10, 10);
    // Nothing to wait for until the fade starts.
    BOOST_CHECK_EQUAL(model->ScriptKawaiSync(), 1);
    model->ScriptStartColourFade();
    BOOST_CHECK_EQUAL(model->ScriptKawaiSync(), -1);
    Frames(30, 0.05f);
    model->ScriptSetColourFade(0, 0, 0, 100, 100, 100, 0, 0, 0);
    model->ScriptStartColourFade();
    Frames(2);
}

BOOST_AUTO_TEST_CASE(PartsCanBeHiddenAndShown){
    model->ScriptSetPartVisible(0, false);
    model->ScriptSetPartVisible(5, false);
    model->ScriptSetPartVisible(-1, true);
    model->ScriptShowAllParts();
}

BOOST_AUTO_TEST_CASE(EyesAndBlinking){
    model->ScriptSetEyes(0, 1, 2);
    model->ScriptSetBlinking(false);
    Frames(10);
    model->ScriptSetBlinking(true);
    Frames(40, 0.1f);
}

BOOST_AUTO_TEST_CASE(BonesOfAModelWithoutSkeleton){
    model->ScriptTwistBones(10, 20, 30);
    model->ScriptResetLook();
    const auto position = model->ScriptGetBonePosition(0);
    const auto end = model->ScriptGetBoneEnd(0, 1.0f);
    BOOST_CHECK_EQUAL(std::get<0>(position), 0.0f);
    BOOST_CHECK_EQUAL(std::get<0>(end), 0.0f);
}

BOOST_AUTO_TEST_CASE(AttachingModelsThatDoNotExist){
    BOOST_CHECK(!model->ScriptAttachModel("missing.mesh", 0, 0, 0, 0));
    BOOST_CHECK(model->ScriptAttachModel("", -1, 0, 0, 0));
}

BOOST_AUTO_TEST_CASE(ResourcesAreReleased){
    model->ScriptSetAlpha(0.5f);
    model->ScriptSetTint(1, 0, 0);
    model->ReleaseResources();
}

BOOST_AUTO_TEST_SUITE_END()
