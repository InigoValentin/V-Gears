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

#include <algorithm>
#include <cmath>
#include <tuple>
#include <OgreString.h>
#include "EntityCollision.h"
#include "EntityDirection.h"
#include "engine/script/ScriptManager.h"

/**
 * Action types.
 */
enum ActionType{

    /**
     * No action.
     */
    AT_NONE,

    /**
     * Linear action.
     *
     * It starts and ends at full speed.
     */
    AT_LINEAR,

    /**
     * Smooth action.
     *
     * The action speed steadily increases when started, and it steadily
     * decreases before the end.
     */
    AT_SMOOTH
};

/**
 * The direction for an entity turn.
 */
enum TurnDirection{

    /**
     * Turn clockwise.
     */
    TD_CLOCKWISE,

    /**
     * Turn anticlockwise.
     */
    TD_ANTICLOCKWISE,

    /**
     * Choose direction automatically.
     *
     * The direction in which the turn is shorter will be selected.
     */
    TD_CLOSEST,

    /**
     * Turn from the current angle to the given one as numbers, without choosing a way, so an
     * angle of more than a turn gives several turns.
     */
    TD_DIRECT
};

/**
 * Linear movement modes.
 */
enum LinearMovement{

    /**
     * Move down.
     */
    LM_UP_TO_DOWN,

    /**
     * Move up.
     */
    LM_DOWN_TO_UP,

    /**
     * Move right.
     */
    LM_LEFT_TO_RIGHT,

    /**
     * Move left.
     */
    LM_RIGHT_TO_LEFT
};

/**
 * Any entity in a field.
 */
/**
 * Arc cosine of a ratio, in radians, that never gives NaN.
 *
 * The cosine of the angle between two vectors can end up a bit over 1 or under -1 because of float
 * rounding (for example when moving exactly along an axis), and acosf gives NaN then. A NaN
 * rotation breaks the bounding box of the entity and Ogre asserts. A zero length vector gives 0.
 *
 * @param[in] dot The dot product of the vectors.
 * @param[in] length_product The product of the lengths of the vectors.
 */
inline float SafeAcos(const float dot, const float length_product){
    if (!(length_product > 0.0f)) return 0.0f;
    return std::acos(std::max(-1.0f, std::min(1.0f, dot / length_product)));
}

class Entity{

    public:

        /**
         * Entity animation states.
         */
        enum AnimationState{

            /**
             * An animation has been requested.
             */
            REQUESTED_ANIMATION,

            /**
             * An animation is set to play automatically.
             */
            AUTO_ANIMATION
        };

        /**
         * Types of animations.
         */
        enum AnimationPlayType{

            /**
             * Default animation mode.
             *
             * @todo Same as PLAY_ONCE?
             */
            PLAY_DEFAULT,

            /**
             * Play the animation once, then stop.
             */
            PLAY_ONCE,

            /**
             * Play an animation in a continous loop.
             */
            PLAY_LOOPED
        };

        /**
         * Entity state.
         */
        enum State{

            /**
             * No state.
             *
             * The entity has not been placed or it has been removed.
             */
            NONE,

            /**
             * The entity is attached to the walkmesh.
             */
            WALKMESH,

            /**
             * The entity is in the middle of a linear movement.
             */
            LINEAR,

            /**
             * The entity is in the middle of a jump.
             */
            JUMP,

            /**
             * The entity has completed an action and needs to be reattached
             * to the walkmesh before continuing execution.
             */
            NEEDS_TO_REATTACH
        };

        /**
         * Constructor.
         *
         * @param[in] name Entity name.
         * @param[in] node Scene node to which the entity should be attached.
         */
        Entity(const Ogre::String& name, Ogre::SceneNode* node);

        /**
         * Destructor.
         */
        virtual ~Entity();

        /**
         * Updates the entity status.
         */
        virtual void Update();

        /**
         * Draws the debug overlay of the entity, if the debug variable asks for it.
         *
         * Level 1 draws the direction marker, the collision shapes and the name and the
         * animation. Level 2 adds the position, the move state and the path of the move. The
         * text has the colour of the kind of entity (see GetDebugColour).
         *
         * @param[in] is_player True if it is the playable entity.
         */
        virtual void UpdateDebug(const bool is_player);

        /**
         * Gets the colour of the entity in the debug overlay, by its kind: green for the player,
         * orange while it is moving, yellow if it can be talked to, white if it is solid and grey
         * if it has no collision. An invisible entity is dimmed.
         *
         * @param[in] is_player True if it is the playable entity.
         * @return The colour.
         */
        Ogre::ColourValue GetDebugColour(const bool is_player) const;

        /**
         * Gets the details of the entity for the debug list, which depend on the module: the
         * triangle, the move state and the radii in a field, the terrain in the world map, and the
         * HP and statuses in a battle.
         *
         * @return The details, in a single short line.
         */
        Ogre::String GetDebugDetails() const;

        /**
         * Hides the direction marker and the collision shapes of the debug overlay. The entities
         * of the field are hidden during a battle, and nothing else would hide their shapes.
         */
        void HideDebugShapes();

        /**
         * Checks if the debug overlay doesn't show the entity.
         *
         * @return True if it is hidden.
         */
        bool IsDebugHidden() const;

        /**
         * Retrieves the entity name.
         *
         * @return The entity name.
         */
        const Ogre::String& GetName() const;

        /**
         * Sets the entity position.
         *
         * @param[in] position Entity's new position.
         */
        void SetPosition(const Ogre::Vector3& position);

        /**
         * Sets the entity position.
         *
         * It also resets the walkmesh triangle to reattach entity to walkmesh
         * again if needed.
         *
         * @param[in] x Entity's new position X coordinate.
         * @param[in] y Entity's new position Y coordinate.
         * @param[in] z Entity's new position Z coordinate.
         */
        void ScriptSetPosition(const float x, const float y, const float z);

        /**
         * Sets the position of the entity and the walkmesh triangle that the script says it stands on (XYZI).
         *
         * The entity is placed on the walkmesh when it moves, and until then the scripts that ask for its triangle
         * (the spots of the excavation of the bone village compare it with the one of the player) get this one.
         *
         * @param[in] x X coordinate.
         * @param[in] y Y coordinate.
         * @param[in] z Z coordinate.
         * @param[in] triangle Index of the triangle of the walkmesh.
         */
        void ScriptSetPosition(const float x, const float y, const float z, const int triangle);

        /**
         * Sets the X and Y position from a script, keeping Z and the visibility, solidity and
         * talkability of the entity. The walkmesh triangle is looked up again on the next move.
         */
        void ScriptSetPositionXY(const float x, const float y);

        /**
         * Moves the entity by the specified position offset.
         *
         * @param[in] x X coordinate offset.
         * @param[in] y Y coordinate offset.
         * @param[in] z Z coordinate offset.
         */
        void ScriptMoveBy(const float x, const float y, const float z);

        /**
         * Retrieves the entity position.
         *
         * @return The entity position.
         */
        const Ogre::Vector3 GetPosition() const;

        /**
         * Retrieves the entity position.
         *
         * @return The X, Y and Z coordinates for Lua scripts.
         */
        std::tuple<float, float, float> ScriptGetPosition() const;

        /**
         * Sets the entity position.
         *
         * @param[in] position The entity new position.
         * @todo Offset to what?
         */
        void SetOffset(const Ogre::Vector3& position);

        /**
         * Retrieves the entity position.
         *
         * @return The entity position.
         * @todo Offset to what?
         */
        const Ogre::Vector3 GetOffset() const;

        /**
         * Sets the entity rotation.
         *
         * @param[in] rotation The entity rotation, in degrees.
         */
        void SetRotation(const Ogre::Degree& rotation);

        /**
         * Sets the entity rotation.
         *
         * @param[in] rotation The entity rotation (0-360).
         */
        void ScriptSetRotation(const float rotation);

        /**
         * Retrieves the entity rotation.
         *
         * @return The entity rotation, in degrees.
         */
        Ogre::Degree GetRotation() const;

        /**
         * Retrieves the entity rotation.
         *
         * @return The entity rotation (0-360).
         */
        float ScriptGetRotation() const;

        /**
         * Sets the entity scale.
         *
         * @param[in] scale Three dimensional scale.
         */
        virtual void setScale(const Ogre::Vector3 &scale);

        /**
         * Sets the entity scale from a script.
         *
         * @param[in] x Scale on the X axis.
         * @param[in] y Scale on the Y axis.
         * @param[in] z Scale on the Z axis.
         */
        void ScriptSetScale(const float x, const float y, const float z);

        /**
         * Rotates the model of the entity relative to the entity itself, for example to tilt the
         * mesh of a visual effect. It doesn't change the direction the entity faces.
         *
         * @param[in] x Rotation around the X axis of the model, in degrees.
         * @param[in] y Rotation around the Y axis of the model, in degrees.
         * @param[in] z Rotation around the Z axis of the model, in degrees.
         */
        void ScriptSetModelRotation(const float x, const float y, const float z);

        /**
         * Blend modes for entities used as visual effects.
         */
        enum EffectBlend{
            /** Normal drawing. */
            BLEND_NORMAL = 0,
            /** Colours are added to the ones behind, for fire, light and so on. */
            BLEND_ADDITIVE = 1,
            /** Standard transparency. */
            BLEND_ALPHA = 2,
        };

        /**
         * Sets how the entity is blended with the scene. Meant for visual effects.
         *
         * @param[in] blend The blend mode, one of {@see EffectBlend}.
         */
        virtual void ScriptSetBlend(const int blend){}

        /**
         * Sets the entity opacity. Needs a blend mode other than normal. For additive blend it
         * scales the brightness.
         *
         * @param[in] alpha Opacity between 0 and 1.
         */
        virtual void ScriptSetAlpha(const float alpha){}

        /**
         * Multiplies the colours of the model by a colour. Only for the additive blend, and it replaces
         * the brightness set with {@see ScriptSetAlpha}.
         *
         * @param[in] r Red between 0 and 1.
         * @param[in] g Green between 0 and 1.
         * @param[in] b Blue between 0 and 1.
         */
        virtual void ScriptSetTint(const float r, const float g, const float b){}

        /**
         * Adds the same turn to every bone of the skeleton, over the pose the model has the first time
         * it's called. The animation stays stopped until {@see ScriptResetLook}. The angles are the ones
         * of the battle animations of the original game.
         *
         * @param[in] x Degrees added to the X angle of every bone.
         * @param[in] y Degrees added to the Y (vertical) angle.
         * @param[in] z Degrees added to the Z angle.
         */
        virtual void ScriptTwistBones(const float x, const float y, const float z){}

        /**
         * Undoes {@see ScriptSetBlend}, {@see ScriptSetAlpha}, {@see ScriptSetTint},
         * {@see ScriptSetTexture} and {@see ScriptTwistBones}.
         */
        virtual void ScriptResetLook(){}

        /**
         * Makes the model of a field see-through or opaque (the TRNSP operation of KAWAI). Its
         * colours are kept.
         *
         * @param[in] transparent True to make it see-through.
         */
        virtual void ScriptSetTransparent(const bool transparent){}

        /**
         * Adds a value to the colours of the model, which replaces the one added before (the AMBNT
         * operation of KAWAI).
         *
         * @param[in] red Red to add, from -255 to 255.
         * @param[in] green Green to add.
         * @param[in] blue Blue to add.
         */
        virtual void ScriptSetColourOffset(const int red, const int green, const int blue){}

        /**
         * Sets the eyes of a character (the EYETX operation of KAWAI). Both open and a third
         * value of 0 let the character blink again; anything else stops the blinking.
         *
         * @param[in] left Left eye: 1 open, 2 closed, anything else leaves the eyes as they are.
         * @param[in] right Right eye, as the left one.
         * @param[in] third The third operand of the instruction.
         */
        virtual void ScriptSetEyes(const int left, const int right, const int third){}

        /**
         * Lets the character blink or stops it (BLINK). Characters blink by default.
         *
         * @param[in] blink True to blink.
         */
        virtual void ScriptSetBlinking(const bool blink){}

        /**
         * Prepares a fade of the colour added to the model (the LIGHT operation of KAWAI), see
         * ColourFade. It starts with {@see ScriptStartColourFade}.
         */
        virtual void ScriptSetColourFade(
          const int red, const int green, const int blue, const int end_red, const int end_green,
          const int end_blue, const int step_red, const int step_green, const int step_blue
        ){}

        /**
         * Starts the fade of the colour of the model. Another operation on the look of the model
         * stops it.
         */
        virtual void ScriptStartColourFade(){}

        /**
         * Waits for the effect of the model to end (KAWIW).
         *
         * @return -1 if the script has to wait, 1 if there is nothing to wait for.
         */
        virtual int ScriptKawaiSync(){return 1;}

        /**
         * Makes the model glint every so often, like the chests and the materia (the SHINE
         * operation of KAWAI), or stops it.
         *
         * @param[in] shine True to glint.
         */
        virtual void ScriptSetShine(const bool shine){}

        /**
         * Shows or hides a part of the model (the SBOBJ operation of KAWAI). The parts are the
         * pieces of the model that the bones have, in the order of the bones.
         *
         * @param[in] part Number of the part.
         * @param[in] visible True to show it.
         */
        virtual void ScriptSetPartVisible(const int part, const bool visible){}

        /**
         * Shows all the parts of the model (the RESET operation of KAWAI).
         */
        virtual void ScriptShowAllParts(){}

        /**
         * Puts an image on the model, for the effect meshes that have no texture in the files because
         * the code of the original effect chooses it. Call it before {@see ScriptSetAlpha}.
         *
         * @param[in] texture Name of the image, a resource of the battle models or of the images.
         */
        virtual void ScriptSetTexture(const char* texture){}

        /**
         * Gets the position in the scene of a bone of the skeleton of the model, for the effects that
         * start from a part of a creature. Bones are called bone0, bone1...
         *
         * @param[in] bone Number of the bone.
         * @return X, Y and Z in the scene (0, 0, 0 if there is no such bone).
         */
        virtual std::tuple<float, float, float> ScriptGetBonePosition(const int bone){
            return std::make_tuple(0.0f, 0.0f, 0.0f);
        }

        /**
         * Gets the position in the scene of the end of a bone of the skeleton of the entity.
         *
         * @param[in] bone Number of the bone.
         * @param[in] length Length of the bone, in the units of the model.
         * @return The position, all zeros if there is no such bone.
         */
        virtual std::tuple<float, float, float> ScriptGetBoneEnd(const int bone, const float length){
            return std::make_tuple(0.0f, 0.0f, 0.0f);
        }

        /**
         * Attaches another model to a bone of this entity's skeleton, like the weapon a battle character
         * holds. A previously attached model is replaced.
         *
         * @param[in] model Mesh file of the model to attach, a resource of the same group as the entity.
         *     An empty name only removes the attached model.
         * @param[in] bone Number of the bone to attach the model to (-1 for the last bone of the skeleton).
         * @param[in] rx Extra rotation of the model around its own X axis, in degrees.
         * @param[in] ry Extra rotation around its Y axis, in degrees.
         * @param[in] rz Extra rotation around its Z axis, in degrees.
         * @return True if the model was attached or removed.
         */
        virtual bool ScriptAttachModel(
          const char* model, const int bone, const float rx, const float ry, const float rz
        ){return false;}

        /**
         * Frees the resources that were created for the entity, before it is removed.
         */
        virtual void ReleaseResources(){}

        /**
         * Sets the entity index in the field.
         *
         * @param[in] index Index of the entity.
         */
        void SetIndex(const int index);

        /**
         * Retrieves the entity index in the field.
         *
         * @return Index of the entity.
         */
        int GetIndex();

        /**
         * Sets the entity's absolute orientation.
         *
         * @param[in] root_orientation The entity's new orientation.
         */
        virtual void setRootOrientation(
          const Ogre::Quaternion &root_orientation
        );

        /**
         * Retrieves the entity's height.
         *
         * @return The entity's height.
         */
        float GetHeight() const;

        /**
         * Sets the entity collision height and updates its debug proxies.
         *
         * @param[in] height Height in map units.
         */
        void SetHeight(const float height);

        /**
         * Sets the orientation of the debug collision proxies.
         *
         * @param[in] orientation Proxy orientation relative to the entity.
         */
        void SetCollisionDebugOrientation(const Ogre::Quaternion& orientation);

        /**
         * Sets the entity's solid radius.
         *
         * The solid radius is used to detect collisions.
         *
         * @param[in] radius The solid radius.
         * @todo Is it in pixels?
         */
        void SetSolidRadius(const float radius);

        /**
         * Retrieves the entity's solid radius.
         *
         * The solid radius is used to detect collisions.
         *
         * @return The solid radius.
         * @todo Is it in pixels?
         */
        float GetSolidRadius() const;

        /**
         * Makes the entity solid or non-solid.
         *
         * Solid entities can produce collisions.
         *
         * @param[in] solid True to make the entity solid, false otherwise.
         */
        void SetSolid(const bool solid);

        /**
         * Checks if the entity is solid.
         *
         * Solid entities can produce collisions.
         *
         * @return True if the entity is solid, false otherwise.
         */
        bool IsSolid() const;

        /**
         * Sets the entity talk radius.
         *
         * The talk radius is the maximum distance at which an entity can be
         * talked to or interacted with.
         *
         * @param[in] radius The talk radius.
         * @todo Is it in pixels?
         */
        void SetTalkRadius(const float radius);

        /**
         * Retrieves the entity talk radius.
         *
         * The talk radius is the maximum distance at which an entity can be
         * talked to or interacted with.
         *
         * @return The talk radius.
         * @todo Is it in pixels?
         */
        float GetTalkRadius() const;

        /**
         * Sets an entity as talkable or non-talkable.
         *
         * Talkable units can be talked to or interacted with.
         *
         * @param[in] talkable True to make the entity talkable, false to make
         * it non-talkable.
         */
        void SetTalkable(const bool talkable);

        /**
         * Checks if an entity is talkable or non-talkable.
         *
         * Talkable units can be talked to or interacted with.
         *
         * @return True if the entity is talkable, false if it's not.
         */
        bool IsTalkable() const;

        /**
         * Makes the entity visible or invisible.
         *
         * Invisible entities can't be interacted with.
         *
         * @param[in] visible True to make the unit visible, false to make it
         * invisible.
         */
        virtual void SetVisible(const bool visible) = 0;

        /**
         * Checks if the entity is visible or invisible.
         *
         * Invisible entities can't be interacted with.
         *
         * @return True if the unit is visible, false if it's invisible.
         */
        virtual bool IsVisible() const = 0;

        /**
         * Retrieves the duration of an animation.
         *
         * @param[in] animation Animation name.
         * @return The animation length in seconds, 0 if the animation doesn't exist or the entity
         * has no animations.
         */
        virtual float GetAnimationLength(const Ogre::String& animation) const;

        /**
         * Retrieves the number of animations of the entity.
         *
         * @return The number of animations, 0 if the entity has no animations.
         */
        virtual unsigned int GetAnimationCount() const;

        /**
         * Gets if the entity has an animation.
         *
         * @param[in] animation The name of the animation.
         * @return True if it has it. The entities without a model have none.
         */
        virtual bool HasAnimation(const Ogre::String& animation) const;

        /**
         * Gets the name of an animation by its position, in the order they were added to the model.
         *
         * @param[in] index Position of the animation, starting at 0.
         * @return The name, empty if there is no such animation.
         */
        virtual Ogre::String GetAnimationName(const unsigned int index) const;

        /**
         * Plays, looped, the animation at a position (see GetAnimationName).
         *
         * @param[in] index Position of the animation, starting at 0.
         */
        void ScriptPlayAnimationIndex(const unsigned int index);

        /**
         * Sets the default animation to the one at a position (see GetAnimationName).
         *
         * @param[in] index Position of the animation, starting at 0.
         */
        void ScriptSetDefaultAnimationIndex(const unsigned int index);

        /**
         * Plays an animation the way DFANM does: DFANM doesn't start anything in the original, it only changes the
         * animation that the entity shows when it has nothing else to do. An entity that already shows that animation
         * (the frame held by an animation that was played once, so the phase of a rotation is not the first one) goes
         * on from where it is. Any other starts the animation from the beginning.
         *
         * @param[in] animation The name of the animation.
         */
        void ScriptPlayAnimationKeep(const char* animation);

        /**
         * Gets the time position of the animation that is playing.
         *
         * @return The time in seconds, 0 if the entity has no animation.
         */
        virtual float GetAnimationTime() const;

        /**
         * Retrieves the duration of an animation.
         *
         * To be called from Lua scripts.
         *
         * @param[in] animation Animation name.
         * @return The animation length in seconds, 0 if it doesn't exist.
         */
        float ScriptGetAnimationLength(const char* animation) const;

        /**
         * Sets the entity's state.
         *
         * @param[in] state The entity's state.
         */
        void SetState(const State state);

        /**
         * Retrieves the entity's state.
         *
         * @return The entity's state.
         */
        State GetState() const;

        /**
         * Sets the entity's automatic movement speed.
         *
         * @param[in] speed Automatic movement speed.
         * @todo Describe where this speed is used, and max and mins or
         * references.
         */
        void SetMoveAutoSpeed(const float speed);

        /**
         * Retrieves the entity's automatic movement speed.
         *
         * @return Automatic movement speed.
         * @todo Describe where this speed is used, and max and mins or
         * references.
         */
        float GetMoveAutoSpeed() const;

        /**
         * Retrieves the entity's walking speed.
         *
         * @return Walking speed.
         * @todo Describe where this speed is used, and max and mins or
         * references.
         */
        float GetMoveWalkSpeed() const;

        /**
         * Retrieves the entity's running speed.
         *
         * @return Running speed.
         * @todo Describe where this speed is used, and max and mins or
         * references.
         */
        float GetMoveRunSpeed() const;

        /**
         * Sets the entity's movement destination position.
         *
         * @param[in] target The destination position.
         */
        void SetMovePosition(const Ogre::Vector3& target);

        /**
         * Retrieves the entity's movement destination position.
         *
         * @return The destination position.
         */
        const Ogre::Vector3& GetMovePosition() const;

        /**
         * Retrieves the distance to destination.
         *
         * It's the distance between the entity's current position and it's
         * current movement destination point.
         *
         * @return The distance to destination.
         * @todo Verify this description. Also, indicate units (pixels?).
         */
        float GetMoveStopDistance() const;

        /**
         * Checks whether the current move was requested by a script.
         *
         * @return True for scripted movement.
         */
        bool IsScriptedMove() const;

        /**
         * Sets the destination triangle in the walkmesh.
         *
         * Sets the units destination to one of the walkmesh triangles. The
         * movement will stop once the unit enters the triangle.
         *
         * @param[in] triangle Destination triangle in the walkmesh.
         */
        void SetMoveTriangleId(const int triangle);

        /**
         * Sets the destination triangle in the walkmesh.
         *
         * @return Destination triangle in the walkmesh.
         */
        int GetMoveTriangleId() const;

        /**
         * The triangle that the scripts see.
         *
         * When a linear move ends (a ladder) the entity stands on the triangle that is closest to where it is, but the
         * scripts (the check after LADER) expect the destination triangle that they gave, which a walkmesh may not have
         * at the place (the ladder of rcktbas1 gives 151, which is far away). Until the entity moves again this returns
         * that destination triangle.
         */
        int ScriptGetMoveTriangleId() const;

        /** Makes the scripts see the real triangle again. */
        void ClearScriptTriangle();

        /**
         * Makes the scripts see a triangle as the one of the entity until it moves again, as the
         * destination of a jump (the walkmesh can have another triangle over the same point).
         *
         * @param[in] triangle The triangle, -1 for the real one.
         */
        void SetScriptTriangle(const int triangle);

        /**
         * Enables or disables autorotation while the entity is moving.
         *
         * @param[in] rotate If true, the entity will rotate automatically
         * while moving. If false, the entity will not rotate.
         */
        void SetMoveAutoRotation(const bool rotate);

        /**
         * Checks if the unit can autorotate while it's moving.
         *
         * @return If true, the entity will rotate automatically while moving.
         * If false, the entity will not rotate.
         */
        bool GetMoveAutoRotation() const;

        /**
         * Enables or disables autoanimation while the entity is moving.
         *
         * @param[in] animate If true, the entity will animate automatically
         * while moving. If false, the entity will not animate.
         */
        void SetMoveAutoAnimation(const bool animate);

        /**
         * Checks if the unit can autoanimate while it's moving.
         *
         * @return If true, the entity will animate automatically while moving.
         * If false, the entity will not animate.
         */
        bool GetMoveAutoAnimation() const;

        /**
         * Retrieves the entity's walk animation name.
         *
         * @return The walk animation name.
         */
        const Ogre::String& GetMoveAnimationWalkName() const;

        /**
         * Sets the animations played when the entity moves on its own.
         *
         * @param[in] walk Name of the walk animation.
         * @param[in] run Name of the run animation.
         */
        void SetMoveAnimations(const char* walk, const char* run);

        /**
         * Retrieves the entity's run animation name.
         *
         * @return The run animation name.
         */
        const Ogre::String& GetMoveAnimationRunName() const;

        /**
         * Makes the entity move to a point in the map.
         *
         * @param[in] x X coordinate of the destination point.
         * @param[in] y Y coordinate of the destination point.
         */
        void ScriptMoveToPosition(const float x, const float y);

        /**
         * Makes the unit move towards another in the map.
         *
         * @param[in] entity entity to move towards.
         */
        void ScriptMoveToEntity(Entity* entity);

        /**
         * Waits for entity's movement to end.
         *
         * @return Always -1.
         */
        int ScriptMoveSync();

        /**
         * Stops any scripted move or linear movement, without resuming the scripts that wait for it.
         *
         * Used when the scripts that started the movement are removed.
         */
        void ScriptStopMovement();

        /**
         * Waits for the jump to finish.
         *
         * @return Always -1.
         */
        int ScriptJumpSync();

        /**
         * Cancels the entity's current movement.
         *
         * It also clears the movement sync queue.
         */
        void UnsetMove();

        /**
         * Linearly moves the entity.
         *
         * @param[in] x X coordinate of the destination point.
         * @param[in] y Y coordinate of the destination point.
         * @param[in] z Z coordinate of the destination point.
         * @param[in] movement Movement direction.
         * @param[in] animation Movement animation.
         * @param[in] orientation Orientation during the animation.
         * @param[in] dest_triangle Triangle to place the entity after the
         * linear movement.
         */
        void ScriptLinearToPosition(
          const float x, const float y, const float z, const LinearMovement movement,
          const char* animation, const float orientation, const int dest_triangle
        );

        /**
         * Adds the unit linear movement to the sync queue.
         *
         * @return Always -1.
         * @todo Properly describe this.
         */
        int ScriptLinearSync();

        /**
         * Linearly moves the entity.
         *
         * @param[in] end Destination point.
         * @param[in] movement Movement direction.
         * @param[in] animation Movement animation.
         * @param[in] orientation Orientation during the animation.
         * @param[in] dest_triangle Triangle to place the entity after the
         * linear movement.
         */
        void SetLinear(
          const Ogre::Vector3& end, const LinearMovement movement,
          const Ogre::String& animation, const float orientation, const int dest_triangle
        );

        /**
         * Cancels the entity's current linear movement.
         *
         * It also clears the movement sync queue.
         *
         * @param at_start True if the entity ended the move back at its start (a ladder that the
         * player went down again): it is then in the triangle where it started, not in the
         * destination one.
         */
        void UnsetLinear(const bool at_start = false);

        /**
         * Retrieves the entity's current linear movement.
         *
         * @return Current linear movement.
         */
        LinearMovement GetLinearMovement() const;

        /**
         * Retrieves the starting point of the current linear movement.
         *
         * @return Starting point.
         */
        const Ogre::Vector3& GetLinearStart() const;

        /**
         * Retrieves the ending point of the current linear movement.
         *
         * @return Ending point.
         */
        const Ogre::Vector3& GetLinearEnd() const;

        /**
         * Retrieves the ending triangle of the current linear movement.
         *
         * @return Ending triangle.
         */
        const int GetLinearDestTriangle() const;

        /**
         * Tells if a linear movement (a ladder) has ended since the last time this was asked, and forgets it.
         *
         * The lines of the field (triggers) only start when the player walks to them, but a ladder leaves the
         * player standing at the end, where the line of the next part of the scene (the choice of ways at the
         * top of a cliff) can be.
         *
         * @return True if a linear movement ended.
         */
        bool ConsumeLinearArrival();

        /**
         * Makes the unit jump to a point in the field.
         *
         * @param[in] x X coordinate of the jump destination point.
         * @param[in] y Y coordinate of the jump destination point.
         * @param[in] z Maximum height of the jump.
         * @param[in] seconds Jump duration.
         * @param[in] dest_triangle Triangle to place the entity after the
         * jump.
         */
        void ScriptJumpToPosition(
          const float x, const float y, const float z, const float seconds, const int dest_triangle
        );

        /**
         * Makes the unit jump to a point in the field.
         *
         * @param[in] jump_to The jump destination point.
         * @param[in] seconds Jump duration.
         * @param[in] dest_triangle Triangle to place the entity after the
         * jump.
         */
        void SetJump(const Ogre::Vector3& jump_to, const float seconds, const int dest_triangle);

        /**
         * Cancels the entity's current jump.
         *
         * It also clears the movement sync queue.
         */
        void UnsetJump();

        /**
         * Retrieves the starting point of the current jump.
         *
         * @return Starting point.
         */
        const Ogre::Vector3& GetJumpStart() const;

        /**
         * Retrieves the ending point of the current jump.
         *
         * @return Ending point.
         */
        const Ogre::Vector3& GetJumpEnd() const;

        /**
         * Gets the total duration of the jump.
         *
         * @return Jump total duration, in seconds.
         */
        float GetJumpSeconds() const;

        /**
         * Sets the current duration of the jump.
         *
         * @param[in] seconds Jump current duration, in seconds.
         */
        void SetJumpCurrentSeconds(const float seconds);

        /**
         * Gets the current duration of the jump.
         *
         * @return Jump current duration, in seconds.
         */
        float GetJumpCurrentSeconds() const;

        /**
         * Retrieves the ending triangle of the current jump.
         *
         * @return Ending triangle.
         */
        const int GetJumpDestTriangle() const;

        /**
         * @todo Understand and document.
         *
         * @param[in] x X coordinate of the destination point.
         * @param[in] y Y coordinate of the destination point.
         * @param[in] z Z coordinate of the destination point.
         * @param[in] type Type of action.
         * @param[in] seconds Duration of the action, in seconds.
         */
        void ScriptOffsetToPosition(
          const float x, const float y, const float z,
          const ActionType type, const float seconds
        );

        /**
         * @todo Understand and document.
         *
         * @return Always -1.
         */
        int ScriptOffsetSync();

        /**
         * @todo Understand and document.
         */
        void UnsetOffset();

        /**
         * @todo Understand and document.
         *
         * @return Starting position.
         */
        const Ogre::Vector3& GetOffsetPositionStart() const;

        /**
         * @todo Understand and document.
         *
         * @return Ending position.
         */
        const Ogre::Vector3& GetOffsetPositionEnd() const;

        /**
         * @todo Understand and document.
         *
         * @return The action type.
         */
        ActionType GetOffsetType() const;

        /**
         * @todo Understand and document.
         *
         * @return Action total duration in seconds.
         */
        float GetOffsetSeconds() const;

        /**
         * @todo Understand and document.
         *
         * @param[in] seconds Action current duration in seconds.
         */
        void SetOffsetCurrentSeconds(const float seconds);

        /**
         * @todo Understand and document.
         *
         * @return Action current duration in seconds.
         */
        float GetOffsetCurrentSeconds() const;

        /**
         * Makes the entity turn to a fixed direction.
         *
         * @param[in] direction Final direction to turn the entity's to.
         * @param[in] turn_direction Direction of the turn.
         * @param[in] turn_type Turn mode.
         * @param[in] seconds Total turn duration, in seconds.
         */
        void ScriptTurnToDirection(
          const float direction, const TurnDirection turn_direction,
          const ActionType turn_type, const float seconds
        );

        /**
         * Makes the entity turn towards another entity.
         *
         * @param[in] entity Entity to turn to.
         * @param[in] turn_direction Direction of the turn.
         * @param[in] seconds Total turn duration, in seconds.
         */
        void ScriptTurnToEntity(
          Entity* entity, const TurnDirection turn_direction,
          const float seconds
        );

        /**
         * Makes the entity face another entity at once.
         *
         * @param[in] entity Entity to face.
         */
        void ScriptFaceEntity(Entity* entity);

        /**
         * Adds the entity's turn to the sync queue.
         *
         * @return Always -1.
         * @todo Properly describe this.
         */
        int ScriptTurnSync();

        /**
         * Makes the entity turn towards a point or another entity.
         *
         * @param[in] direction_to Final direction to turn the entity's to.
         * @param[in] entity Entity to turn to.
         * @param[in] turn_direction Direction of the turn.
         * @param[in] turn_type Turn mode.
         * @param[in] seconds Total turn duration, in seconds.
         * @todo What if the point
         */
        void SetTurn(
          const Ogre::Degree& direction_to, Entity* entity, const TurnDirection turn_direction,
          const ActionType turn_type, const float seconds
        );

        /**
         * Cancels the entity's current jump.
         *
         * It also clears the movement sync queue.
         */
        void UnsetTurn();

        /**
         * Calculates the turn angle.
         *
         * If the turn direction is {@see TD_CLOSEST}, the result is the
         * smallest angle between the two orientations. Otherwise, is the angle
         * in the specified turn direction.
         *
         * @param[in] start Starting angle.
         * @param[in] end Ending angle.
         * @return[in] Calculated turn angle.
         */
        Ogre::Degree CalculateTurnAngle(const Ogre::Degree& start, const Ogre::Degree& end) const;

        /**
         * Retrieves the turn staring orientation.
         *
         * @return The turn starting orientation.
         */
        Ogre::Degree GetTurnDirectionStart() const;

        /**
         * Retrieves the turn ending orientation.
         *
         * @return The turn ending orientation.
         */
        Ogre::Degree GetTurnDirectionEnd() const;

        /**
         * Retrieves the turn type.
         *
         * @return The turn type.
         */
        ActionType GetTurnType() const;

        /**
         * Retrieves the turn total duration.
         *
         * @return The turn total duration, in seconds.
         */
        float GetTurnSeconds() const;

        /**
         * Counts a frame of the wait of a turn before it moves: the two frames after it is
         * ordered.
         *
         * @return True if the turn must not move this frame.
         */
        bool HoldTurnFrame();

        /**
         * Sets the turn current duration.
         *
         * @param[in] seconds The turn current duration, in seconds.
         */
        void SetTurnCurrentSeconds(const float seconds);

        /**
         * Retrieves the turn current duration.
         *
         * @return The turn current duration, in seconds.
         */
        float GetTurnCurrentSeconds() const;

        /**
         * Sets the animation speed.
         *
         * @param[in] speed The animation speed.
         * @todo Indicate units, max and mins, or references.
         */
        void ScriptSetAnimationSpeed(const float speed);

        /**
         * Retrieves the entity's default animation name.
         *
         * @return The default animation name.
         */
        const Ogre::String& GetDefaultAnimationName() const;

        /**
         * Retrieves the entity's current animation name.
         *
         * @return The current animation name.
         */
        const Ogre::String& GetCurrentAnimationName() const;

        /**
         * Retrieves the entity's current animation state.
         *
         * @return The current animation state.
         */
        AnimationState GetAnimationState() const;

        /**
         * Plays one of the entity's animations.
         *
         * @param[in] animation Name of the animation to play.
         * @param[in] state The animation initial state.
         * @param[in] play_type The animation play type, to play it once or in
         * a loop.
         * @param[in] start Animation starting point in time, in seconds.
         * @param[in] end Animation ending point in time, in seconds.
         */
        virtual void PlayAnimation(
          const Ogre::String& animation, AnimationState state,
          AnimationPlayType play_type, const float start, const float end
        ) = 0;

        /**
         * Resumes an animation.
         *
         * @param[in] animation Name of the animation to resume.
         */
        virtual void PlayAnimationContinue(const Ogre::String& animation) = 0;

        /**
         * Updates the animation state.
         *
         * @param[in] delta The animation delta.
         */
        virtual void UpdateAnimation(const float delta) = 0;

        /**
         * Plays one of the entity's animations.
         *
         * @param[in] name Name of the animation to play.
         */
        void ScriptPlayAnimation(const char* name);

        /**
         * Stops one of the entity's animations.
         *
         * @param[in] name Name of the animation to stop.
         */
        void ScriptPlayAnimationStop(const char* name);

        /**
         * Plays one of the entity's animations.
         *
         * @param[in] name Name of the animation to play.
         * @param[in] start Animation starting point in time, in seconds.
         * @param[in] end Animation ending point in time, in seconds.
         */
        void ScriptPlayAnimation(const char* name, const float start, const float end);

        /**
         * Stops one of the entity's animations.
         *
         * @param[in] name Name of the animation to stop.
         * @param[in] start Animation starting point in time, in seconds.
         * @param[in] end Animation ending point in time, in seconds.
         */
        void ScriptPlayAnimationStop(const char* name, const float start, const float end);

        /**
         * Sets the default animation of the entity.
         *
         * @param[in] animation Name of the default animation.
         */
        void ScriptSetDefaultAnimation(const char* animation);

        /**
         * Sets the animation of the entity when it stands, which is also the one it goes back to
         * after the default one of a scene (see CCANM).
         *
         * @param[in] animation Name of the animation.
         */
        void ScriptSetStandAnimation(const char* animation);

        /**
         * @return Name of the animation of the entity when it stands.
         */
        const Ogre::String& GetStandAnimationName() const;

        /**
         * Sets the animation the entity plays when it walks.
         *
         * @param[in] animation Name of the animation.
         */
        void ScriptSetWalkAnimation(const char* animation);

        /**
         * Sets the animation the entity plays when it runs.
         *
         * @param[in] animation Name of the animation.
         */
        void ScriptSetRunAnimation(const char* animation);

        /**
         * Keeps the entity facing the same way while it moves (FCFIX), until a script makes it
         * walk.
         *
         * @param[in] fixed True to keep the direction.
         */
        void ScriptSetDirectionFixed(const bool fixed);

        /**
         * Stops the animation being played, holding its current pose (ANIMB). The scripts that
         * wait for it go on.
         */
        void ScriptStopAnimation();

        /**
         * Hides the debug information of the entity (see the config variable debug_entity).
         *
         * For entities that are created in large numbers while the game runs, like the meshes of
         * the effects of the battles, so they don't fill the debug text of the screen.
         *
         * @param[in] hidden True to not show any debug information.
         */
        void SetDebugHidden(const bool hidden);

        /**
         * Adds the entity's animation to the sync queue.
         *
         * @return Always -1.
         * @todo Properly describe this.
         */
        int ScriptAnimationSync();

        /**
         * Assigns the entity as a character.
         *
         * Marks the entity as a character, and assigns a character name and ID. If the ID is
         * passed as a negative number, the entity will no longer be considered a character.
         *
         * @param[in] char_id The character name.
         */
        void SetCharacter(int char_id);

        /**
         * Checks if the entity is a character.
         *
         * An entity is not a character until {@see SetCharacter} has been called.
         *
         * @return True if the entity is a character, false otherwise.
         */
        bool IsCharacter();

        /**
         * Retrieves the entity's character ID.
         *
         * @return The character ID, or a negative value if the entity is not a character.
         */
        int GetCharacterId();

        /**
         * Checks if the entity is a line.
         *
         * @return True if the entity is a line, false otherwise.
         */
        bool IsLine();

    protected:

        /**
         * The name of the entity.
         */
        Ogre::String name_;

        /**
         * The scene node the entity is attached to.
         */
        Ogre::SceneNode* scene_node_;

        /**
         * The entity's model.
         */
        Ogre::SceneNode* model_node_;

        /**
         * The entity's root node.
         */
        Ogre::SceneNode* model_root_node_;

        /**
         * The entity's height.
         */
        float height_;

        /**
         * The entity's direction node.
         */
        Ogre::SceneNode* direction_node_;

        /**
         * The entity's direction.
         */
        EntityDirection* direction_;

        /**
         * The entity's collision node.
         */
        Ogre::SceneNode* solid_collision_node_;

        /**
         * The entity's collision.
         */
        EntityCollision* solid_collision_;

        /**
         * The entity's solid radius.
         */
        float solid_radius_;

        /**
         * Indicates it the entity is solid and can handle collisions.
         */
        bool solid_;

        /**
         * The entity's talk collision node.
         */
        Ogre::SceneNode* talk_collision_node_;

        /**
         * The entity's talk collision.
         */
        EntityCollision* talk_collision_;

        /**
         * The radius at which the entity can be interacted with.
         */
        float talk_radius_;

        /**
         * Indicates if the entity can be interacted with.
         */
        bool talkable_;

        /**
         * Entity's movement status.
         */
        State state_;

        /**
         * Entity's movement sync queue.
         */
        std::vector<ScriptId> sync_;

        /**
         * The entity's automatic movement speed.
         */
        float move_auto_speed_;

        /**
         * The entity's walking speed.
         */
        float move_walk_speed_;

        /**
         * The entity's running speed.
         */
        float move_run_speed_;

        /**
         * The entity's movement destination point.
         */
        Ogre::Vector3 move_position_;

        /**
         * The entity's movement destination entity.
         */
        Entity* move_entity_;

        /**
         * Distance between the entity and it's movement destination point.
         */
        float move_stop_distance_;

        bool scripted_move_;

        /**
         * Entity's movement destination triangle ID.
         */
        int move_triangle_id_;

        /**
         * Indicates if the entity can rotate while moving.
         */
        bool move_auto_rotation_;

        /**
         * Indicates that a script keeps the direction of the entity while it moves.
         */
        bool direction_fixed_ = false;

        /**
         * Animation of the entity when it stands.
         */
        Ogre::String animation_stand_ = "Idle";

        /**
         * Indicates if the entity can animate while moving.
         */
        bool move_auto_animation_;

        /**
         * The name of the entity's walk animation.
         */
        Ogre::String move_animation_walk_;

        /**
         * The name of the entity's run animation.
         */
        Ogre::String move_animation_run_;

        /**
         * The entity's linear movement direction.
         */
        LinearMovement linear_movement_;

        /**
         * The linear movement starting point.
         */
        Ogre::Vector3 linear_start_;

        /**
         * The linear movement ending point.
         */
        Ogre::Vector3 linear_end_;

        /**
         * Triangle to set the entity on after a linear movement.
         */
        int linear_dest_triangle_;

        /**
         * Triangle that the entity was in when the linear movement started, or -1.
         */
        int linear_start_triangle_ = -1;

        /** Destination triangle of the last linear move that ended, or -1 (see ScriptGetMoveTriangleId). */
        int script_triangle_ = -1;

        /** A linear movement ended and the lines have not been checked since (see ConsumeLinearArrival). */
        bool linear_arrived_ = false;

        /**
         * The jump starting point.
         */
        Ogre::Vector3 jump_start_;

        /**
         * The jump ending point.
         */
        Ogre::Vector3 jump_end_;

        /**
         * Total jump duration.
         */
        float jump_seconds_;

        /**
         * Current jump duration.
         */
        float jump_current_seconds_;

        /**
         * Used to store solidity status before a jump.
         */
        bool jump_was_solid_;

        /**
         * Triangle to set the entity on after a jump.
         */
        int jump_dest_triangle_;

        /**
         * @todo Understand and document.
         */
        Ogre::Vector3 offset_position_start_;

        /**
         * @todo Understand and document.
         */
        Ogre::Vector3 offset_position_end_;

        /**
         * @todo Understand and document.
         */
        ActionType offset_type_;

        /**
         * @todo Understand and document.
         */
        float offset_seconds_;

        /**
         * @todo Understand and document.
         */
        float offset_current_seconds_;

        /**
         * @todo Understand and document.
         */
        std::vector<ScriptId> offset_sync_;

        /**
         * Turn movement direction.
         */
        TurnDirection turn_direction_;

        /**
         * Turn initial orientation.
         */
        Ogre::Degree turn_direction_start_;

        /**
         * Turn final orientation.
         */
        Ogre::Degree turn_direction_end_;

        /**
         * The turn destination entity.
         */
        Entity* turn_entity_;

        /**
         * The turn type.
         */
        ActionType turn_type_;

        /**
         * Total turn duration.
         */
        float turn_seconds_;

        /**
         * Current turn duration.
         */
        float turn_current_seconds_;

        /**
         * Frames the turn still has to wait before it moves.
         */
        int turn_held_frames_ = 0;

        /**
         * Entity's turning sync queue.
         */
        std::vector<ScriptId> turn_sync_;

        /**
         * The animation speed.
         */
        float animation_speed_;

        /**
         * The entity's current animation name.
         */
        Ogre::String animation_current_name_;

        /**
         * Entity's animation sync queue.
         */
        std::vector<ScriptId> animation_sync_;

        /**
         * The entity's current animation state.
         */
        AnimationState animation_state_;

        /**
         * The entity's current animation type.
         */
        AnimationPlayType animation_play_type_;

        /**
         * The name of the entity's default name.
         */
        Ogre::String animation_default_;

        /**
         * @todo Understand and document.
         */
        float animation_end_time_;

        /**
         * Seconds left that the animation has to wait before it can end. A range of one frame
         * (start and end equal) lasts a frame of the original game (1/30 s), not an update of the
         * engine, so the scripts that play an animation frame by frame are not faster at a high
         * frame rate.
         */
        float animation_hold_ = 0.0f;

        /**
         * Indicates if an automation must be played automatically.
         */
        bool animation_auto_play_;

    private:

        /**
         * Constructor.
         */
        Entity();

        /**
         * Calculates the angular distance to an entity.
         *
         * @param[in] entity Entity to calculate the angular distance to.
         * @return Angular distance to the specified entity.
         */
        Ogre::Degree GetDirectionToEntity(Entity* entity) const;

        /**
         * Indicates if the entity is a playable character.
         */
        bool is_character_;

        /**
         * The ID of the playable character the entity is, if any.
         */
        int character_id_;

        /**
         * Index of the entity on the field.
         */
        int index_;

        /**
         * Indicates if the entity is a line.
         */
        bool is_line_;

        /**
         * Indicates if the debug information of the entity is never shown.
         */
        bool debug_hidden_;

};

