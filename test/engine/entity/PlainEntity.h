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

#pragma once

#include "engine/entity/Entity.h"

/**
 * An entity without a model: it keeps its visibility and ignores animations.
 */
class PlainEntity : public Entity{

    public:

        PlainEntity(const std::string& name, Ogre::SceneNode* node): Entity(name, node){}

        void SetVisible(const bool visible) override{visible_ = visible;}

        bool IsVisible() const override{return visible_;}

        void PlayAnimation(
          const Ogre::String&, AnimationState, AnimationPlayType, const float, const float
        ) override{}

        void PlayAnimationContinue(const Ogre::String&) override{}

        void UpdateAnimation(const float) override{}

    private:

        bool visible_ = true;
};
