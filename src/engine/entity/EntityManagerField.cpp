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

#include <algorithm>
#include <cmath>
#include <string>
#include <tuple>
#include <OgreMath.h>
#include "engine/Timer.h"
#include "engine/graphics/CameraManager.h"
#include "engine/ui/UiManager.h"
#include "engine/ui/UiWidget.h"
#include "engine/entity/EntityManager.h"
#include "common/Logger.h"
#include "engine/script/ScriptManager.h"

void EntityManager::UpdateField(){
    // Update all entity scripts
    ScriptManager::getSingleton().Update(ScriptManager::ENTITY);
    DrawFieldHelp();
    // The player is walking if there is a move set by the input and the player is on the walkmesh: the
    // directional keys also climb the ladders and can be held in a jump, and that is not walking.
    bool walked = player_entity_ != nullptr && player_move_ != Ogre::Vector3::ZERO
      && (player_entity_->GetState() == Entity::WALKMESH || player_entity_->GetState() == Entity::NONE);
    if (walked) ApplyPlayerInput();

    for (unsigned int i = 0; i < entity_.size(); ++ i){
        entity_[i]->Update();
        // It's not needed to update movements it delta time == 0 (for example
        // if time is stopped)
        if (Timer::getSingleton().GetGameTimeDelta() == 0) continue;
        UpdateFieldEntity(entity_[i]);
    }
    if (IsFieldModule()){
        triggers_.CheckContacts(player_entity_, player_lock_, entity_);
        // The doors and similar background triggers follow the player on every frame, whether the
        // player moves or not, and also while the player can't be controlled.
        if (player_entity_ != nullptr && player_entity_->IsSolid())
            triggers_.UpdateBackgroundLines(player_entity_, entity_triggers_);
    }
    // Reset player move. It already must be handled in update
    player_move_ = Ogre::Vector3::ZERO;
    player_run_ = false;
    if (
      background_2d_.GetScrollType() != Background2D::NONE
      && !IsScrollStopped(movie_player_.ScriptIsPlaying(), background_movie_)
    ) SetNextScrollStep();
    background_2d_.Update();
    // A walk that ended in a ladder or a jump is not one. The state of a step that reached its place
    // is NONE (the move is unset), as it is when the player stands, so that one is still a walk.
    if (
      walked && player_entity_->GetState() != Entity::WALKMESH
      && player_entity_->GetState() != Entity::NONE
    ) walked = false;
    // This can start a battle and change the module, so it's the last thing to do.
    encounters_.Update(player_entity_, player_lock_, walked);
    // The movie follows the speed of the game, so the scenes that are timed with it stay in sync.
    // Its sound doesn't, so at any other speed they drift apart.
    movie_player_.Update(Timer::getSingleton().GetGameTimeDelta());
    screen_fade_.Update(Timer::getSingleton().GetGameTimeDelta());
}

void EntityManager::ApplyPlayerInput(){
    const Entity::State state = player_entity_->GetState();
    if (state == Entity::WALKMESH || state == Entity::NONE){
        // A scripted walk of an entity that isn't the player keeps the last triangle when it goes
        // over an edge, so the stored triangle can be far from the position. Reattach to the
        // walkmesh before moving manually, otherwise every move would be blocked.
        if (!movement_.IsInCurrentTriangle(*player_entity_))
            movement_.PlaceOnWalkmesh(player_entity_);

        // The directional keys are relative to the screen. Rotate them to the field's move
        // rotation here, once per frame. This can't be done in Input, which runs once for each
        // event, so the rotation would be applied several times when there is more than one event
        // in the frame (diagonals, running, ...). player_move_ stays as the raw input, which is
        // what ladders need.
        Ogre::Quaternion rotation;
        rotation.FromAngleAxis(player_move_rotation_, Ogre::Vector3::UNIT_Z);
        // Normalized, so diagonals aren't faster than straight moves.
        Ogre::Vector3 input = player_move_;
        input.normalise();
        const Ogre::Vector3 walk_move = rotation * input
          * (player_entity_->GetMoveWalkSpeed() * player_speed_scale_
            * Timer::getSingleton().GetGameTimeDelta());
        player_entity_->SetMovePosition(player_entity_->GetPosition() + walk_move);
        player_entity_->SetState(Entity::WALKMESH);
    }

    // HACK: If manually moving, make playable entity solid.
    // Some scripts 'forget' to make the playable entity solid at the end of them, and if it
    // remains non-solid, it can't interact with lines (i.e. it cant' use gateways).
    player_entity_->SetSolid(true);
}

void EntityManager::UpdateFieldEntity(Entity* entity){
    // Update screen scroll.
    if (
      background_2d_.GetAutoScrollEntity() == entity
      && !IsScrollStopped(movie_player_.ScriptIsPlaying(), background_movie_)
    ) background_2d_.SetFollowScroll(background_2d_.GetEntityScroll(entity));
    // Update offset.
    if (entity->GetOffsetType() != AT_NONE) SetNextOffsetStep(entity);
    // Update turn.
    if (entity->GetTurnType() != AT_NONE) SetNextTurnStep(entity);
    // Update movement.
    switch (entity->GetState()){
        case Entity::WALKMESH:
            UpdateWalkingEntity(entity);
            break;
        case Entity::LINEAR:
            CheckTriggers(entity, entity->GetPosition());
            movement_.LinearStep(entity);
            break;
        case Entity::JUMP:
            movement_.JumpStep(entity);
            break;
        case Entity::NEEDS_TO_REATTACH:
            if (movement_.PlaceOnWalkmesh(entity)) entity->SetState(Entity::WALKMESH);
            else entity->SetState(Entity::NONE);
            // The entity stands in this frame, whatever its new state is.
            UpdateStandingEntity(entity);
            break;
        case Entity::NONE:
            UpdateStandingEntity(entity);
            break;
    }
}

void EntityManager::UpdateWalkingEntity(Entity* entity){
    // Try set entity on walkmesh if it's still don't has triangle.
    if (entity->GetMoveTriangleId() == -1 && !movement_.PlaceOnWalkmesh(entity)){
        LOG_TRIVIAL("Can't set entity '" + entity->GetName() + "' on walkmesh. Finish move.");
        entity->UnsetMove();
    }
    if (entity->GetState() != Entity::WALKMESH) return;

    const float speed = GetWalkingSpeed(entity);
    const bool moved = WalkEntity(entity, speed);
    // The scripts set the animation of a scene as the default one (DFANM) and don't set it back,
    // but the player stands normally again as soon as they walk in the original game (blin67_3,
    // where Cloud ends the scene crouched).
    // A model without the stand animation (the dressed Cloud of Wall Market has no Idle) keeps the
    // default one of its script, as it is the one it stands with.
    if (
      moved && !player_lock_ && player_entity_ == entity
      && entity->GetDefaultAnimationName() != entity->GetStandAnimationName()
      && entity->HasAnimation(entity->GetStandAnimationName())
    ){
        entity->ScriptSetDefaultAnimation(entity->GetStandAnimationName().c_str());
    }
    if (entity->GetMoveAutoAnimation() == false) return;
    if (moved){
        // The player runs when the run key is pressed, at 4 times the walking speed. The scripts
        // move the entities at their own speeds, which are above that of the player walking and
        // are mostly walks (the flower girl of the church walks away with a speed twice the one of
        // the player, and the animation of her run doesn't move her legs), so they only run at the
        // speed at which the player does.
        const bool scripted = player_lock_ || player_entity_ != entity;
        const float run_speed = scripted ? entity->GetMoveWalkSpeed() * 4 : entity->GetMoveRunSpeed();
        entity->PlayAnimationContinue(
          speed >= run_speed ? entity->GetMoveAnimationRunName() : entity->GetMoveAnimationWalkName()
        );
    }
    else if (entity->GetAnimationState() != Entity::REQUESTED_ANIMATION)
        entity->PlayAnimationContinue(entity->GetDefaultAnimationName());
}

void EntityManager::UpdateStandingEntity(Entity* entity){
    CheckTriggers(entity, entity->GetPosition());
    if (entity->GetAnimationState() != Entity::REQUESTED_ANIMATION)
        entity->PlayAnimationContinue(entity->GetDefaultAnimationName());
}

float EntityManager::GetWalkingSpeed(const Entity* entity) const{
    if (player_lock_ || player_entity_ != entity) return entity->GetMoveAutoSpeed();
    float speed = entity->GetMoveWalkSpeed() * player_speed_scale_;
    // TODO: Set as a constant. Or even better, as a configurable variable.
    // The run key inverts the default movement.
    if (player_run_ != player_default_run_) speed *= 4;
    return speed;
}

bool EntityManager::WalkEntity(Entity* entity, const float speed){
    float remaining_time = Timer::getSingleton().GetGameTimeDelta();
    if (!entity->IsScriptedMove() || !(speed > 0.0f))
        return movement_.Walk(entity, speed, remaining_time);
    const float max_step_time = 0.2f / speed;
    bool any_move = false;
    while (remaining_time > 0.0f && entity->GetState() == Entity::WALKMESH){
        const float step_time = std::min(remaining_time, max_step_time);
        if (!movement_.Walk(entity, speed, step_time)) break;
        any_move = true;
        remaining_time -= step_time;
    }
    return any_move;
}

void EntityManager::SetNextOffsetStep(Entity* entity){
    // TODO: Allow this while on battle mode?
    ActionType type = entity->GetOffsetType();
    float total = entity->GetOffsetSeconds();
    float current = entity->GetOffsetCurrentSeconds();
    current += Timer::getSingleton().GetGameTimeDelta();
    current = (current > total) ? total : current;
    Ogre::Vector3 start = entity->GetOffsetPositionStart();
    Ogre::Vector3 end = entity->GetOffsetPositionEnd();
    // An offset of zero seconds is done at once. Dividing would give NaN.
    float x = (total > 0.0f) ? current / total : 1.0f;
    if (std::isnan(x)) x = 0.0f;
    float smooth_modifier = (type == AT_SMOOTH) ? -2 * x * x * x + 3 * x * x : x;
    Ogre::Vector3 offset = start + (end - start) * smooth_modifier;
    entity->SetOffset(offset);
    if (current == total) entity->UnsetOffset();
    else entity->SetOffsetCurrentSeconds(current);
}

void EntityManager::SetNextTurnStep(Entity* entity){
    // In the original game the scripts asked right after the order still see the direction the
    // entity had: the soldiers of the parade of jundoc1a read the one of their neighbour to turn
    // like them. Here such a script starts two frames later (the one that asks for it goes on the
    // next frame, and the script asked for starts the one after).
    if (entity->HoldTurnFrame()) return;
    // TODO: Allow this while on battle mode?
    ActionType type = entity->GetTurnType();
    float total = entity->GetTurnSeconds();
    float current = entity->GetTurnCurrentSeconds();
    current += Timer::getSingleton().GetGameTimeDelta();
    current = (current > total) ? total : current;
    Ogre::Degree start = entity->GetTurnDirectionStart();
    Ogre::Degree end = entity->GetTurnDirectionEnd();
    // A turn of zero seconds is done at once. Dividing would give NaN, and a NaN rotation breaks
    // the bounding box of the entity.
    float x = (total > 0.0f) ? current / total : 1.0f;
    float smooth_modifier = (type == AT_SMOOTH) ? -2 * x * x * x + 3 * x * x : x;
    Ogre::Degree rotation = start + (end - start) * smooth_modifier;
    entity->SetRotation(rotation);
    if (current == total) entity->UnsetTurn();
    else entity->SetTurnCurrentSeconds(current);
}

void EntityManager::SetNextScrollStep(){
    // TODO: Allow this on battle mode?
    background_2d_.UpdateScrollTarget();
    Background2D::SCROLL_TYPE type = background_2d_.GetScrollType();
    float total = background_2d_.GetScrollSeconds();
    float current = background_2d_.GetScrollCurrentSeconds();
    current += Timer::getSingleton().GetGameTimeDelta();
    current = (current > total) ? total : current;
    Ogre::Vector2 start = background_2d_.GetScrollPositionStart();
    Ogre::Vector2 end = background_2d_.GetScrollPositionEnd();
    float x = (total > 0.0f) ? current / total : 1.0f;
    float smooth_modifier = (type == Background2D::SMOOTH) ? -2 * x * x * x + 3 * x * x : x;
    Ogre::Vector2 scroll = start + (end - start) * smooth_modifier;
    background_2d_.SetScroll(scroll);
    if (current == total) background_2d_.UnsetScroll();
    else background_2d_.SetScrollCurrentSeconds(current);
}

void EntityManager::DrawFieldHelp(const bool allowed){
    // The sprites are in a screen of the UI, so they are drawn over everything in the map.
    const int marks_count = 24;
    UiManager* ui = UiManager::getSingletonPtr();
    if (ui == nullptr) return;
    if (field_help_marks_.empty()){
        for (int i = 1; i <= marks_count; ++ i){
            FieldHelpSprite mark;
            mark.widget = ui->GetWidget("FieldHelp.Container.Mark" + std::to_string(i));
            field_help_marks_.push_back(mark);
        }
        field_help_hand_.widget = ui->GetWidget("FieldHelp.Container.Hand");
    }
    for (FieldHelpSprite& mark : field_help_marks_) if (mark.widget != nullptr) mark.widget->SetVisible(false);
    if (field_help_hand_.widget != nullptr) field_help_hand_.widget->SetVisible(false);
    // The help is not shown over a movie: it would point at places of the field that the movie hides.
    if (
      !allowed || !IsFieldModule() || !field_help_visible_ || field_display_hidden_
      || CameraManager::getSingleton().GetCurrentCamera() == nullptr || movie_player_.ScriptIsPlaying()
    ) return;

    // A point of the field to the units of the container. The size of the sprites is the scale of the container in
    // the screen file, so the places are divided by it.
    UiWidget* container = ui->GetWidget("FieldHelp.Container");
    const float scale = (container != nullptr && container->GetFinalScale().x > 0.0f) ? container->GetFinalScale().x : 1.0f;
    const float to_container = 1.0f / scale;
    auto project = [&](const Ogre::Vector3& position, float& x, float& y){
        const std::tuple<float, float, float> point
          = CameraManager::getSingleton().ScriptProjectToUi(position.x, position.y, position.z);
        // Behind the camera.
        if (std::get<2>(point) > 0) return false;
        x = std::get<0>(point) * to_container;
        y = std::get<1>(point) * to_container;
        return true;
    };
    auto set_image = [](FieldHelpSprite& sprite, const int image, const std::string& name){
        if (sprite.image == image) return;
        sprite.image = image;
        sprite.widget->SetImage(name.c_str());
    };
    // The arrows have five pictures, and the original plays them in a loop.
    const float time = Timer::getSingleton().GetSystemTimeTotal();
    const int frame = static_cast<int>(time * 10.0f) % 5;
    size_t used = 0;
    for (const FieldArrow& arrow : field_arrows_){
        if (used >= field_help_marks_.size()) break;
        FieldHelpSprite& mark = field_help_marks_[used];
        if (mark.widget == nullptr) break;
        float x, y;
        if (!project(arrow.position, x, y)) continue;
        // The tip of the arrow, which is at the bottom, is on the point.
        const bool ladder = arrow.type == 2;
        set_image(
          mark, (ladder ? 10 : 0) + frame,
          std::string("icons/pointer_") + (ladder ? "ladder_" : "gateway_") + std::to_string(frame) + ".png"
        );
        mark.widget->SetX(0.0f, x - 9.0f);
        mark.widget->SetY(0.0f, y - 12.0f);
        mark.widget->SetVisible(true);
        ++ used;
    }
    // The pointer over the player: only while it can be controlled.
    if (
      field_help_hand_.widget != nullptr && !field_pointer_hidden_ && player_entity_ != nullptr && !player_lock_
      && player_entity_->IsVisible()
    ){
        float x, y;
        if (project(player_entity_->GetPosition() + Ogre::Vector3(0, 0, player_entity_->GetHeight() + 0.05f), x, y)){
            set_image(field_help_hand_, 0, "icons/pointer_position.png");
            // The tip of the finger, at the bottom left of the picture, is over the head.
            field_help_hand_.widget->SetX(0.0f, x - 3.0f);
            field_help_hand_.widget->SetY(0.0f, y - 24.0f);
            field_help_hand_.widget->SetVisible(true);
        }
    }
}
