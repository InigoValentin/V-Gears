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

#include "Entity.h"
#include "ColourFade.h"

/**
 * A 3D model for an entity.
 */
class EntityModel : public Entity{

    public:

        /**
         * Constructor. Creates an entity model.
         *
         * The models will be looked for in the resource groups FIELD_MODELS, BATTLE_MODELS or
         * WORLD_MODELS, depending on the module the {@see EntityManager} is currerntly set to.
         *
         * @param[in] name Entity name.
         * @param[in] file_name File with the model data.
         * @param[in] node Scene node to attach the model to.
         */
        EntityModel(
          const Ogre::String& name, const Ogre::String file_name,
          Ogre::SceneNode* node, const Ogre::String& resource_group = ""
        );
        virtual ~EntityModel();

        /**
         * Updates the model status.
         */
        virtual void Update();

        /**
         * Toggles the model visibility.
         *
         * @param[in] visible True to make the model visible, false to turn it
         * invisible.
         */
        virtual void SetVisible(const bool visible);

        /**
         * Checks the model visibility.
         *
         * @return True if the model is visible, false if it's invisible.
         */
        virtual bool IsVisible() const;

        virtual float GetAnimationLength(const Ogre::String& animation) const;

        virtual float GetAnimationTime() const;

        virtual unsigned int GetAnimationCount() const;
        virtual Ogre::String GetAnimationName(const unsigned int index) const;

        Ogre::Entity* GetModel();

        virtual void ScriptSetBlend(const int blend);

        virtual void ScriptSetAlpha(const float alpha);

        virtual void ScriptSetTexture(const char* texture);

        virtual void ScriptSetTint(const float r, const float g, const float b);

        virtual void ScriptTwistBones(const float x, const float y, const float z);

        virtual void ScriptResetLook();

        virtual void ScriptSetTransparent(const bool transparent);

        virtual void ScriptSetColourOffset(const int red, const int green, const int blue);

        virtual void ScriptSetEyes(const int left, const int right, const int third);

        virtual void ScriptSetBlinking(const bool blink);

        virtual void ScriptSetColourFade(
          const int red, const int green, const int blue, const int end_red, const int end_green,
          const int end_blue, const int step_red, const int step_green, const int step_blue
        );

        virtual void ScriptStartColourFade();

        virtual int ScriptKawaiSync();

        virtual void ScriptSetShine(const bool shine);

        virtual void ScriptSetPartVisible(const int part, const bool visible);

        virtual void ScriptShowAllParts();

        virtual std::tuple<float, float, float> ScriptGetBonePosition(const int bone);

        virtual std::tuple<float, float, float> ScriptGetBoneEnd(const int bone, const float length);

        virtual bool ScriptAttachModel(
          const char* model, const int bone, const float rx, const float ry, const float rz
        );

        virtual void ReleaseResources();

        /**
         * Plays an animation of the model.
         *
         * @param[in] animation Name of the animation to play.
         * @param[in] state Initial state of the animation.
         * @param[in] play_type Play mode, for single or looped playbacks.
         * @param[in] start Start point in time of the animation, in seconds.
         * @param[in] end End point in time of the animation, in seconds.
         */
        virtual void PlayAnimation(
          const Ogre::String& animation, AnimationState state,
          AnimationPlayType play_type, const float start, const float end
        );

        /**
         * Resumes an animation.
         *
         * @param[in] animation The name of the animation to resume.
         */
        virtual void PlayAnimationContinue(const Ogre::String& animation);

        /**
         * Stops the animation that is playing, and leaves the model in its bind pose.
         */
        void StopAnimation();

        /**
         * Shows the first frame of an animation and keeps it still. Calling it again with the same
         * animation does nothing. {@see UnfreezeAnimation()} makes it play.
         *
         * @param[in] animation The name of the animation.
         */
        void PlayAnimationPaused(const Ogre::String& animation);

        /**
         * Makes an animation that was paused with {@see PlayAnimationPaused()} play again.
         */
        void UnfreezeAnimation();

        /**
         * Gets if the model has an animation.
         *
         * @param[in] animation The name of the animation.
         * @return True if it has it.
         */
        bool HasAnimation(const Ogre::String& animation) const override;

        /**
         * Updates the animation.
         *
         * @param[in] delta Ellapsed time.
         */
        virtual void UpdateAnimation(const float delta);

    private:

        /**
         * Gets the material of a part of the model that only this model uses, making it from the shared
         * one the first time.
         */
        Ogre::MaterialPtr OwnMaterial(Ogre::SubEntity* sub_entity);

        /**
         * Sets the alpha of the model in the alpha blend, or the colour it's multiplied by in the
         * additive one.
         */
        void ApplyColour(const Ogre::ColourValue& colour);

        /**
         * Constructor.
         */
        EntityModel();

        /**
         * The model.
         */
        Ogre::Entity* model_;

        /**
         * Model attached to a bone of the skeleton (a weapon), nullptr if there is none.
         */
        Ogre::Entity* attached_model_ = nullptr;

        /**
         * Resource group of the model, to load the attached models from.
         */
        Ogre::String resource_group_;

        /**
         * The current animation state.
         */
        Ogre::AnimationState* animation_current_;

        /// True while {@see PlayAnimationPaused()} keeps the animation still.
        bool animation_frozen_ = false;

        /**
         * Blend mode of the model, one of {@see Entity::EffectBlend}.
         */
        int blend_ = Entity::BLEND_NORMAL;

        /**
         * An eye of the model: the part of the head that has it and the texture of the closed
         * eye.
         */
        struct Eye{

            unsigned int sub_entity;

            Ogre::String closed;

            /**
             * Texture of the open eye, which the part has at first.
             */
            Ogre::String open;
        };

        /**
         * Looks for the eyes of the model, if it hasn't been done.
         */
        void FindEyes();

        /**
         * Draws an eye open or closed.
         *
         * @param[in] side 0 for the left eye, 1 for the right one.
         * @param[in] closed True to close it.
         */
        void DrawEye(const unsigned int side, const bool closed);

        /**
         * Makes the character blink.
         *
         * @param[in] delta Seconds since the last update.
         */
        void UpdateBlinking(const float delta);

        /**
         * The left and right eyes. The texture of the closed one is empty if there is none.
         */
        Eye eyes_[2] = {};

        bool eyes_searched_ = false;

        bool blinking_ = true;

        /**
         * Frames, of 30 in a second, until the next blink.
         */
        int blink_frames_ = 0;

        /**
         * Time not counted yet in blink_frames_.
         */
        float blink_time_ = 0.0f;

        /**
         * Adds a colour to the model, if all its values are from -255 to 255.
         */
        void ApplyColourOffset(const int red, const int green, const int blue);

        /**
         * Runs the fade of the colour.
         *
         * @param[in] delta Seconds since the last update.
         */
        void UpdateColourFade(const float delta);

        /**
         * Stops the fade of the colour, and lets the scripts that wait for it go on.
         */
        void StopColourFade();

        /**
         * Gives the model the colour that is added to it: the one of the operations of KAWAI and
         * the glint.
         */
        void ApplyEmission();

        /**
         * Runs the glint.
         *
         * @param[in] delta Seconds since the last update.
         */
        void UpdateShine(const float delta);

        /**
         * Colour that the operations of KAWAI add, from -1 to 1.
         */
        Ogre::ColourValue colour_offset_ = Ogre::ColourValue(0.0f, 0.0f, 0.0f, 0.0f);

        bool shine_ = false;

        /**
         * Finds the parts of the model, if it hasn't been done.
         */
        void FindParts();

        /**
         * The parts of the model: the sub entities of each one. They come from the names of
         * the parts of the mesh, which are bone/file/group.
         */
        std::vector<std::vector<unsigned int>> parts_;

        bool parts_searched_ = false;

        float shine_time_ = 0.0f;

        /**
         * Brightness that the glint added the last time the model was drawn.
         */
        float shine_level_ = 0.0f;

        ColourFade fade_;

        bool fading_ = false;

        /**
         * Time not run yet by the fade.
         */
        float fade_time_ = 0.0f;

        std::vector<ScriptId> fade_sync_;

        /**
         * Materials created to give this model its own blending, so they are removed with it.
         */
        std::vector<Ogre::String> own_materials_;

        /**
         * The parts that have a material of their own, with the one they had before.
         */
        std::vector<std::pair<Ogre::SubEntity*, Ogre::MaterialPtr>> original_materials_;

        /**
         * Rotations of the bones, without their initial ones, when {@see ScriptTwistBones} was first
         * called. Empty if the bones aren't twisted.
         */
        std::vector<Ogre::Quaternion> twisted_bones_;
};

