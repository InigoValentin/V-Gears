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

#include <cmath>
#include <OgreSceneNode.h>
#include <OgreMaterialManager.h>
#include "engine/config/ConfigVar.h"
#include "engine/graphics/DebugDraw.h"
#include "engine/entity/Entity.h"
#include "engine/entity/EntityManager.h"
#include "common/Logger.h"
#include "engine/WorldMapInterface.h"
#include "engine/script/ScriptManager.h"

ConfigVar cv_debug_entity("debug_entity", "Draw entity debug info", "0");

Entity::Entity(const Ogre::String& name, Ogre::SceneNode* node):
  name_(name),
  scene_node_(node),
  height_(1.0f),
  //solid_radius_(0.24f),
  solid_radius_(0.21f),
  solid_(false),
  talk_radius_(0.45f),
  talkable_(false),
  state_(Entity::NONE),
  move_auto_speed_(0.7f),
  move_walk_speed_(0.7f),
  move_run_speed_(0.8f),
  move_position_(Ogre::Vector3(0, 0, 0)),
  move_entity_(nullptr),
  move_stop_distance_(0.0f),
  scripted_move_(false),
  move_triangle_id_(-1),
  move_auto_rotation_(true),
  move_auto_animation_(true),
  move_animation_walk_("Walk"),
  move_animation_run_("Run"),
  linear_movement_(LM_UP_TO_DOWN),
  linear_start_(0.0f, 0.0f, 0.0f),
  linear_end_(0.0f, 0.0f, 0.0f),
  linear_dest_triangle_(-1),
  jump_start_(0.0f, 0.0f, 0.0f),
  jump_end_(0.0f, 0.0f, 0.0f),
  jump_seconds_(0.0f),
  jump_current_seconds_(0.0f),
  jump_dest_triangle_(-1),
  offset_position_start_(0.0f, 0.0f, 0.0f),
  offset_position_end_(0.0f, 0.0f, 0.0f),
  offset_type_(AT_NONE),
  offset_seconds_(0.0f),
  offset_current_seconds_(0.0f),
  turn_direction_(TD_CLOSEST),
  turn_direction_start_(0),
  turn_direction_end_(0),
  turn_entity_(nullptr),
  turn_type_(AT_NONE),
  turn_seconds_(0.0f),
  turn_current_seconds_(0.0f),
  animation_speed_(1.0f),
  animation_default_("Idle"),
  animation_current_name_(""),
  animation_auto_play_(true),
  animation_state_(Entity::AUTO_ANIMATION),
  animation_play_type_(Entity::PLAY_LOOPED),
  is_character_(false),
  character_id_(-1),
  is_line_(false),
  debug_hidden_(false)
{
    model_root_node_ = scene_node_->createChildSceneNode();
    model_node_ = model_root_node_->createChildSceneNode();
    direction_ = new EntityDirection();
    //direction_->setMaterial("entity/direction");
    Ogre::MaterialPtr mat_direction
      = Ogre::MaterialManager::getSingleton().getByName("entity/direction");
    direction_->setMaterial(mat_direction);
    direction_node_ = scene_node_->createChildSceneNode();
    direction_node_->attachObject(direction_);
    solid_collision_ = new EntityCollision();
    //solid_collision_->setMaterial("entity/solid_collision");
    Ogre::MaterialPtr mat_solid_collision
      = Ogre::MaterialManager::getSingleton().getByName("entity/solid_collision");
    solid_collision_->setMaterial(mat_solid_collision);
    solid_collision_node_ = scene_node_->createChildSceneNode();
    solid_collision_node_->setScale(solid_radius_, solid_radius_, height_);
    solid_collision_node_->attachObject(solid_collision_);
    talk_collision_ = new EntityCollision();
    //talk_collision_->setMaterial("entity/talk_collision");
    Ogre::MaterialPtr mat_talk_collision
      = Ogre::MaterialManager::getSingleton().getByName("entity/talk_collision");
    talk_collision_->setMaterial(mat_talk_collision);
    talk_collision_node_ = scene_node_->createChildSceneNode();
    talk_collision_node_->setScale(talk_radius_, talk_radius_, height_);
    talk_collision_node_->attachObject(talk_collision_);
    model_root_node_->setPosition(Ogre::Vector3::ZERO);
    model_node_->setPosition(Ogre::Vector3::ZERO);
    scene_node_->setPosition(Ogre::Vector3::ZERO);
    LOG_TRIVIAL("Entity '" + name_ + "' created.");
}

Entity::~Entity(){
    delete solid_collision_;
    delete talk_collision_;
    scene_node_->removeAndDestroyAllChildren();
    LOG_TRIVIAL("Entity '" + name_ + "' destroyed.");
}

void Entity::Update() {
    if (move_entity_ != nullptr){
        move_position_ = move_entity_->GetPosition();
        move_stop_distance_ = GetSolidRadius() + move_entity_->GetSolidRadius();
    }
    if (turn_entity_ != nullptr){
        Ogre::Degree angle = GetDirectionToEntity(turn_entity_);
        angle = CalculateTurnAngle(turn_direction_start_, angle);
        turn_direction_end_ = angle;
    }
}

void Entity::SetDebugHidden(const bool hidden){debug_hidden_ = hidden;}

void Entity::HideDebugShapes(){
    direction_node_->setVisible(false);
    solid_collision_node_->setVisible(false);
    talk_collision_node_->setVisible(false);
}

bool Entity::IsDebugHidden() const{return debug_hidden_;}

Ogre::ColourValue Entity::GetDebugColour(const bool is_player) const{
    Ogre::ColourValue colour(0.65f, 0.65f, 0.65f, 1.0f);
    if (is_player) colour = Ogre::ColourValue(0.2f, 1.0f, 0.2f, 1.0f);
    else if (state_ != NONE) colour = Ogre::ColourValue(1.0f, 0.6f, 0.2f, 1.0f);
    else if (talkable_) colour = Ogre::ColourValue(1.0f, 0.9f, 0.2f, 1.0f);
    else if (solid_) colour = Ogre::ColourValue(1.0f, 1.0f, 1.0f, 1.0f);
    if (!IsVisible()){
        colour.r *= 0.5f;
        colour.g *= 0.5f;
        colour.b *= 0.5f;
        colour.a = 0.5f;
    }
    return colour;
}

Ogre::String Entity::GetDebugDetails() const{
    const char* move_state_string[] = {"NONE", "WALKMESH", "LINEAR", "JUMP"};
    const auto number = [](const float value){
        return Ogre::StringConverter::toString(value, 2);
    };
    Ogre::String details;
    EntityManager& manager = EntityManager::getSingleton();
    const VGears::WorldMapInterface* world_map = VGears::WorldMapInterface::Get();
    if (manager.IsWorldModule() && world_map != nullptr){
        const int triangle_index = world_map->GetTerrainTriangleUnderEntity(name_.c_str());
        const Ogre::String terrain_name = world_map->GetTerrainTypeUnderEntity(name_.c_str());
        details = "tri " + (triangle_index < 0 ? Ogre::String("?")
          : Ogre::StringConverter::toString(triangle_index))
          + " " + (terrain_name.empty() ? Ogre::String("?") : terrain_name);
    }
    else if (manager.IsBattleModule()){
        // The scripts know the HP and the statuses of the units.
        details = ScriptManager::getSingleton().BattleUnitInfo(name_);
    }
    else{
        details = "tri " + Ogre::StringConverter::toString(move_triangle_id_);
        if (solid_) details += " solid " + number(solid_radius_);
        if (talkable_) details += " talk " + number(talk_radius_);
    }
    return details + " " + move_state_string[state_];
}

void Entity::UpdateDebug(const bool is_player){
    int debug = debug_hidden_ ? 0 : cv_debug_entity.GetI();
    direction_node_->setVisible(debug > 0);
    solid_collision_node_->setVisible(debug > 0 && solid_);
    talk_collision_node_->setVisible(debug > 0 && talkable_);
    // debug output
    if (debug > 0){
        DEBUG_DRAW.SetColour(GetDebugColour(is_player));
        DEBUG_DRAW.SetScreenSpace(true);
        DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.CENTER);
        DEBUG_DRAW.SetFadeDistance(40, 50);
        Ogre::Vector3 entity_pos = GetPosition();
        DEBUG_DRAW.Text(entity_pos, 0, 0, name_);
        DEBUG_DRAW.Text(entity_pos, 0, 12, animation_current_name_);

        if (debug > 1){
            Ogre::String move_state_string[] = {"NONE", "WALKMESH", "LINEAR", "JUMP"};
            DEBUG_DRAW.Text(entity_pos, 0, 24, Ogre::StringConverter::toString(entity_pos));
            DEBUG_DRAW.Text(entity_pos, 0, 36, move_state_string[state_]);
            switch(state_){
                case Entity::WALKMESH:
                    DEBUG_DRAW.Line3d(entity_pos, move_position_);
                    break;
                case Entity::LINEAR:
                    DEBUG_DRAW.Text(
                      linear_start_, 0, 0,
                      "Start: " + Ogre::StringConverter::toString(linear_start_)
                    );
                    DEBUG_DRAW.Text(
                      linear_end_, 0, 0, "End: " + Ogre::StringConverter::toString(linear_end_)
                    );
                    DEBUG_DRAW.Line3d(linear_start_, linear_end_);
                    break;
                case Entity::JUMP:
                    DEBUG_DRAW.Text(
                      jump_start_, 0, 0, "Start: " + Ogre::StringConverter::toString(jump_start_)
                    );
                    DEBUG_DRAW.Text(
                      jump_end_, 0, 0, "End: " + Ogre::StringConverter::toString(jump_end_)
                    );
                    Ogre::Vector3 distance = jump_end_ - jump_start_;
                    Ogre::Vector3 pos1, pos2, pos3;
                    pos1.x = jump_start_.x + distance.x * 0.25f;
                    pos1.y = jump_start_.y + distance.y * 0.25f;
                    float current1 = jump_seconds_ / 4;
                    pos1.z
                      = current1 * current1 * -13.08f + current1 * ((distance.z)
                      / jump_seconds_ + jump_seconds_ * 13.08f) + jump_start_.z;
                    pos2.x = jump_start_.x + distance.x * 0.5f;
                    pos2.y = jump_start_.y + distance.y * 0.5f;
                    float current2 = current1 * 2;
                    pos2.z
                      = current2 * current2 * -13.08f + current2 * ((distance.z)
                      / jump_seconds_ + jump_seconds_ * 13.08f) + jump_start_.z;
                    pos3.x = jump_start_.x + distance.x * 0.75f;
                    pos3.y = jump_start_.y + distance.y * 0.75f;
                    float current3 = current1 * 3;
                    pos3.z
                      = current3 * current3 * -13.08f + current3 * ((distance.z)
                      / jump_seconds_ + jump_seconds_ * 13.08f) + jump_start_.z;
                    DEBUG_DRAW.Line3d(jump_start_, pos1);
                    DEBUG_DRAW.Line3d(pos1, pos2);
                    DEBUG_DRAW.Line3d(pos2, pos3);
                    DEBUG_DRAW.Line3d(pos3, jump_end_);
                    break;
            }
        }
    }
}

const Ogre::String& Entity::GetName() const{return name_;}

void Entity::SetPosition(const Ogre::Vector3& position){scene_node_->setPosition(position);}

void Entity::ScriptSetPosition(const float x, const float y, const float z){
    script_triangle_ = -1;
    SetPosition(Ogre::Vector3(x, y, z));

    // The position doesn't change if the entity is visible, solid or talkable: the scripts hide an
    // entity (VISI) and place it (XYZI) in any order, and the second one that shows it again would
    // make, for example, the stand-in models (dea, dcl) of the scenes visible from the start.

    // If set from a script:
    // Reset walkmesh triangle to reattach entity to walkmesh again if needed.
    move_triangle_id_ = -1;
}

void Entity::ScriptSetPosition(const float x, const float y, const float z, const int triangle){
    ScriptSetPosition(x, y, z);
    script_triangle_ = triangle;
}

void Entity::ScriptSetPositionXY(const float x, const float y){
    SetPosition(Ogre::Vector3(x, y, GetPosition().z));
    move_triangle_id_ = -1;
}

  void Entity::ScriptMoveBy(const float x, const float y, const float z){
    SetPosition(GetPosition() + Ogre::Vector3(x, y, z));
    move_triangle_id_ = -1;
  }

const Ogre::Vector3 Entity::GetPosition() const{return scene_node_->getPosition();}

std::tuple<float, float, float> Entity::ScriptGetPosition() const{
    Ogre::Vector3 position = scene_node_->getPosition();
  return std::make_tuple(position.x, position.y, position.z);
}

void Entity::SetOffset(const Ogre::Vector3& position){
    assert(model_root_node_);
    model_root_node_->setPosition(position);
}

const Ogre::Vector3 Entity::GetOffset() const{
    assert(model_root_node_);
    return model_root_node_->getPosition();
}

void Entity::SetRotation(const Ogre::Degree& rotation){
    assert(model_root_node_);
    float angle
      = rotation.valueDegrees() - Ogre::Math::Floor(rotation.valueDegrees() / 360.0f) * 360.0f;
    if (angle < 0) angle = 360 + angle;
    Ogre::Quaternion q;
    // On battle module, rotate on Y axis.
    Ogre::Vector3 vec = EntityManager::getSingleton().IsBattleModule()
      ? Ogre::Vector3::UNIT_Y : Ogre::Vector3::UNIT_Z;
    q.FromAngleAxis(Ogre::Radian(Ogre::Degree(angle)), vec);
    model_root_node_->setOrientation(q);
    direction_node_->setOrientation(q);
}

void Entity::ScriptSetRotation(const float rotation){SetRotation(Ogre::Degree(rotation));}

Ogre::Degree Entity::GetRotation() const{
    assert(model_root_node_);
    // The rotation is around the Y axis in battle, around Z in the rest of modules (see
    // {@see SetRotation}), so the angle is twice the angle of the component of that axis.
    const Ogre::Quaternion q = model_root_node_->getOrientation();
    const float axis = EntityManager::getSingleton().IsBattleModule() ? q.y : q.z;
    float angle = Ogre::Degree(Ogre::Radian(2.0f * std::atan2(axis, q.w))).valueDegrees();
    // Same range as set by SetRotation.
    angle = angle - Ogre::Math::Floor(angle / 360.0f) * 360.0f;
    return Ogre::Degree(angle);
}

float Entity::ScriptGetRotation() const{return GetRotation().valueDegrees();}

void Entity::setScale(const Ogre::Vector3 &scale) {
    assert(model_root_node_);
    model_root_node_->setScale(scale);
}

void Entity::ScriptSetScale(const float x, const float y, const float z){
    setScale(Ogre::Vector3(x, y, z));
}

void Entity::ScriptSetModelRotation(const float x, const float y, const float z){
    assert(model_node_);
    model_node_->setOrientation(
      Ogre::Quaternion(Ogre::Degree(z), Ogre::Vector3::UNIT_Z)
      * Ogre::Quaternion(Ogre::Degree(y), Ogre::Vector3::UNIT_Y)
      * Ogre::Quaternion(Ogre::Degree(x), Ogre::Vector3::UNIT_X)
    );
}

void Entity::SetIndex(const int index){
    assert(model_root_node_);
    index_ = index;
}

int Entity::GetIndex(){return index_;}

void Entity::setRootOrientation(const Ogre::Quaternion &root_orientation){
    assert(model_node_);
    model_node_->setOrientation(root_orientation);
}

float Entity::GetHeight() const{return height_;}

void Entity::SetHeight(const float height){
  height_ = height;
  solid_collision_node_->setScale(solid_radius_, solid_radius_, height_);
  talk_collision_node_->setScale(talk_radius_, talk_radius_, height_);
}

void Entity::SetCollisionDebugOrientation(const Ogre::Quaternion& orientation){
  solid_collision_node_->setOrientation(orientation);
  talk_collision_node_->setOrientation(orientation);
}

void Entity::SetSolidRadius(const float radius){
    solid_radius_ = radius;
    solid_collision_node_->setScale(solid_radius_, solid_radius_, height_);
}

float Entity::GetSolidRadius() const{return solid_radius_;}

void Entity::SetSolid(const bool solid){solid_ = solid;}

bool Entity::IsSolid() const{return solid_;}

void Entity::SetTalkRadius(const float radius){
    talk_radius_ = radius;
    talk_collision_node_->setScale(talk_radius_, talk_radius_, height_);
}

float Entity::GetTalkRadius() const{return talk_radius_;}

void Entity::SetTalkable(const bool talkable){talkable_ = talkable;}

bool Entity::IsTalkable() const{return talkable_;}

void Entity::SetState(const Entity::State state){state_ = state;}

Entity::State Entity::GetState() const{return state_;}

void Entity::SetMoveAutoSpeed(const float speed){move_auto_speed_ = speed;}

float Entity::GetMoveAutoSpeed() const{return move_auto_speed_;}

float Entity::GetMoveWalkSpeed() const{return move_walk_speed_;}

float Entity::GetMoveRunSpeed() const{return move_run_speed_;}

void Entity::SetMovePosition(const Ogre::Vector3& target){
  move_position_ = target;
  scripted_move_ = false;
}

const Ogre::Vector3& Entity::GetMovePosition() const{return move_position_;}

float Entity::GetMoveStopDistance() const{return move_stop_distance_;}

bool Entity::IsScriptedMove() const{return scripted_move_;}

void Entity::SetMoveTriangleId(const int triangle){move_triangle_id_ = triangle;}

int Entity::GetMoveTriangleId() const{return move_triangle_id_;}

int Entity::ScriptGetMoveTriangleId() const{return script_triangle_ >= 0 ? script_triangle_ : move_triangle_id_;}

void Entity::ClearScriptTriangle(){script_triangle_ = -1;}

void Entity::SetScriptTriangle(const int triangle){script_triangle_ = triangle;}

void Entity::SetMoveAutoRotation(const bool rotate){move_auto_rotation_ = rotate;}

bool Entity::GetMoveAutoRotation() const{return move_auto_rotation_ && !direction_fixed_;}

void Entity::ScriptSetDirectionFixed(const bool fixed){direction_fixed_ = fixed;}

void Entity::SetMoveAutoAnimation(const bool animate){move_auto_animation_ = animate;}

bool Entity::GetMoveAutoAnimation() const{return move_auto_animation_;}

void Entity::SetMoveAnimations(const char* walk, const char* run){
    move_animation_walk_ = walk;
    move_animation_run_ = run;
}

const Ogre::String& Entity::GetMoveAnimationWalkName() const{return move_animation_walk_;}

const Ogre::String& Entity::GetMoveAnimationRunName() const{return move_animation_run_;}

void Entity::ScriptMoveToPosition(const float x, const float y){
    script_triangle_ = -1;
    direction_fixed_ = false;
    state_ = Entity::WALKMESH;
    move_position_ = Ogre::Vector3(x, y, 0);
    move_entity_ = nullptr;
    move_stop_distance_ = 0;
    scripted_move_ = true;
    LOG_TRIVIAL(
      "Entity '" + name_ + "' set move to walkmesh position '"
      + Ogre::StringConverter::toString(move_position_) + "'."
    );
}

void Entity::ScriptMoveToEntity(Entity* entity){
    script_triangle_ = -1;
    direction_fixed_ = false;
    state_ = Entity::WALKMESH;
    move_position_ = entity->GetPosition();
    move_entity_ = entity;
    move_stop_distance_ = GetSolidRadius() + entity->GetSolidRadius();
    scripted_move_ = true;
    LOG_TRIVIAL("Entity '" + name_ + "' set move to entity '" + entity->GetName() + "'.");
}

int Entity::ScriptMoveSync(){
    // A move that has already ended is not waited for: it would never wake the script up (two entities
    // that move together are waited for one after the other).
    if (!scripted_move_) return 1;
    ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
    sync_.push_back(script);
    LOG_TRIVIAL(
      "Wait entity '" + name_ + "' move for function '"
      + script.function + "' in script entity '" + script.entity + "'."
    );
    return -1;
}

void Entity::ScriptStopMovement(){
    state_ = Entity::NONE;
    move_entity_ = nullptr;
    move_stop_distance_ = 0;
    scripted_move_ = false;
    // A linear movement (a ladder) turns the automatic animation off.
    animation_auto_play_ = true;
    sync_.clear();
}

void Entity::UnsetMove(){
    state_ = Entity::NONE;
    move_entity_ = nullptr;
    move_stop_distance_ = 0;
    scripted_move_ = false;
    for (const auto &script : sync_) ScriptManager::getSingleton().ContinueScriptExecution(script);
    sync_.clear();
}

void Entity::ScriptLinearToPosition(
  const float x, const float y, const float z, const LinearMovement movement,
  const char* animation, const float orientation, const int dest_triangle
){
    Ogre::Vector3 pos = Ogre::Vector3(x, y, z);
    SetLinear(pos, movement, animation, orientation, dest_triangle);
    LOG_TRIVIAL(
      "Entity '" + name_ + "' set linear move to position '"
      + Ogre::StringConverter::toString(pos) + "' with animation '" + animation + "'."
    );
}

int Entity::ScriptLinearSync(){
    ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
    LOG_TRIVIAL(
      "Wait entity '" + name_ + "' linear move for function '"
      + script.function + "' in script entity '" + script.entity + "'."
    );
    sync_.push_back(script);
    return -1;
}

void Entity::SetLinear(
  const Ogre::Vector3& end, const LinearMovement movement,
  const Ogre::String& animation, const float orientation, const int dest_triangle
){
    SetRotation(Ogre::Angle(orientation));
    state_ = Entity::LINEAR;
    linear_movement_ = movement;
    linear_start_ = GetPosition();
    linear_end_ = end;
    linear_dest_triangle_ = dest_triangle;
    linear_start_triangle_ = move_triangle_id_;
    script_triangle_ = -1;
    // Linear animation.
    animation_auto_play_ = false;
    PlayAnimation(animation, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, 0, -1);
    // While moving, the entity is not in a triangle.
    move_triangle_id_ = -1;
}

void Entity::UnsetLinear(const bool at_start){
    state_ = Entity::NONE;
    // Set for NPCs. Playable can end up in two places. A ladder that was climbed back to its start
    // leaves the entity where it was: the scripts tell the two ends apart by the triangle.
    const int triangle = (at_start && linear_start_triangle_ >= 0)
      ? linear_start_triangle_ : linear_dest_triangle_;
    move_triangle_id_ = triangle;
    script_triangle_ = triangle;
    linear_arrived_ = true;
    animation_auto_play_ = true;
    PlayAnimation(animation_default_, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, 0, -1);
    for (size_t i = 0; i < sync_.size(); ++ i)
        ScriptManager::getSingleton().ContinueScriptExecution(sync_[i]);
    sync_.clear();
}

LinearMovement Entity::GetLinearMovement() const{return linear_movement_;}

const Ogre::Vector3& Entity::GetLinearStart() const{return linear_start_;}

const Ogre::Vector3& Entity::GetLinearEnd() const{return linear_end_;}

const int Entity::GetLinearDestTriangle() const{return linear_dest_triangle_;}

bool Entity::ConsumeLinearArrival(){
    const bool arrived = linear_arrived_;
    linear_arrived_ = false;
    return arrived;
}

void Entity::ScriptJumpToPosition(
  const float x, const float y, const float z, const float seconds, const int dest_triangle
){
    float new_z = z;
    // If z is not specified (-1) it is the height of the destination triangle, so the entity
    // lands on the floor of the destination (jumping down a step, for example), and not at the
    // height it jumps from.
    if (z < 0) new_z = EntityManager::getSingleton().GetTriangleHeight(
      dest_triangle, x, y, GetPosition().z
    );
    Ogre::Vector3 jump_to(x, y, new_z);
    SetJump(jump_to, seconds, dest_triangle);
    LOG_TRIVIAL(
      "Entity '" + name_ + "' set jump to position '" + Ogre::StringConverter::toString(jump_to)
      + "' in " + Ogre::StringConverter::toString(seconds) + " seconds."
    );
}

int Entity::ScriptJumpSync(){
    ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
    LOG_TRIVIAL(
      "Wait entity '" + name_ + "' jump for function '"
      + script.function + "' in script entity '" + script.entity + "'."
    );
    sync_.push_back(script);
    return -1;
}

void Entity::SetJump(const Ogre::Vector3& jump_to, const float seconds, const int dest_triangle){
    state_ = Entity::JUMP;
    jump_start_ = GetPosition();
    jump_end_ = jump_to;
    jump_seconds_ = seconds;
    jump_current_seconds_ = 0;
    jump_was_solid_ = IsSolid();
    jump_dest_triangle_ = dest_triangle;
    SetSolid(false);
    // After moving the entity needs to be reattached to the walkmesh.
    move_triangle_id_ = -1;
}

void Entity::UnsetJump(){
    SetSolid(jump_was_solid_);
    move_triangle_id_ = linear_dest_triangle_;
    state_ = Entity::NONE;
    for (size_t i = 0; i < sync_.size(); ++ i)
        ScriptManager::getSingleton().ContinueScriptExecution(sync_[i]);
    sync_.clear();
}

const Ogre::Vector3& Entity::GetJumpStart() const{return jump_start_;}

const Ogre::Vector3& Entity::GetJumpEnd() const{return jump_end_;}

float Entity::GetJumpSeconds() const{return jump_seconds_;}

void Entity::SetJumpCurrentSeconds(const float seconds){jump_current_seconds_ = seconds;}

float Entity::GetJumpCurrentSeconds() const{ return jump_current_seconds_;}

const int Entity::GetJumpDestTriangle() const{return jump_dest_triangle_;}

void Entity::ScriptOffsetToPosition(
  const float x, const float y, const float z, const ActionType type, const float seconds
){
    LOG_TRIVIAL(
      "Entity '" + name_ + "' set offset to position '"
      + Ogre::StringConverter::toString(Ogre::Vector3(x, y, z)) + "'."
    );
    Ogre::Vector3 position = Ogre::Vector3(x, y, z);
    if (type == AT_NONE){
        // An instant offset replaces the one that is running, which must not go on moving the
        // model afterwards (script_3 of ren in pillar_3 ends this way).
        if (offset_type_ != AT_NONE) UnsetOffset();
        this->SetOffset(position);
        return;
    }
    offset_position_start_ = GetOffset();
    offset_position_end_ = position;
    offset_type_ = type;
    offset_seconds_ = seconds;
    offset_current_seconds_ = 0;
}

int Entity::ScriptOffsetSync(){
    // Nothing to wait for if the offset has already finished (the offset of a script that
    // waits for a move that took longer, such as Jenova of shpin_3): nothing would resume it.
    if (offset_type_ == AT_NONE) return 1;
    ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
    LOG_TRIVIAL(
      "Wait entity '" + name_ + "' offset for function '"
      + script.function + "' in script entity '" + script.entity + "'."
    );
    offset_sync_.push_back(script);
    return -1;
}

void Entity::UnsetOffset(){
    offset_type_ = AT_NONE;
    for (unsigned int i = 0; i < offset_sync_.size(); ++ i)
        ScriptManager::getSingleton().ContinueScriptExecution(offset_sync_[i]);
    offset_sync_.clear();
}

const Ogre::Vector3& Entity::GetOffsetPositionStart() const{return offset_position_start_;}

const Ogre::Vector3& Entity::GetOffsetPositionEnd() const{return offset_position_end_;}

ActionType Entity::GetOffsetType() const{return offset_type_;}

float Entity::GetOffsetSeconds() const{return offset_seconds_;}

void Entity::SetOffsetCurrentSeconds(const float seconds){offset_current_seconds_ = seconds;}

float Entity::GetOffsetCurrentSeconds() const{return offset_current_seconds_;}

void Entity::ScriptTurnToDirection(
  const float direction, const TurnDirection turn_direction,
  const ActionType turn_type, const float seconds
){
    SetTurn(Ogre::Degree(direction), nullptr, turn_direction, turn_type, seconds);
    LOG_TRIVIAL(
      "Entity '" + name_ + "' turn to angle '" + Ogre::StringConverter::toString(direction) + "'."
    );
}

void
Entity::ScriptTurnToEntity(Entity* entity, const TurnDirection turn_direction, const float seconds){
    if (entity == nullptr || entity == this){
        LOG_ERROR("Turn to entity: Invalid entity pointer (NULL or self).");
        return;
    }
    Ogre::Degree angle = GetDirectionToEntity(entity);
    SetTurn(angle, entity, turn_direction, AT_SMOOTH, seconds);
    LOG_TRIVIAL("Entity '" + name_ + "' turn to entity '" + entity->GetName() + ".");
}

void Entity::ScriptFaceEntity(Entity* entity){
    if (entity == nullptr || entity == this){
        LOG_ERROR("Face entity: Invalid entity pointer (NULL or self).");
        return;
    }
    SetRotation(GetDirectionToEntity(entity));
    LOG_TRIVIAL("Entity '" + name_ + "' faces entity '" + entity->GetName() + "'.");
}

int Entity::ScriptTurnSync(){
    // The same as the offset: a turn that has already finished is not waited for.
    if (turn_type_ == AT_NONE) return 1;
    ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
    LOG_TRIVIAL(
      "Wait entity '" + name_ + "' turn for function '"
      + script.function + "' in script entity '" + script.entity + "'."
    );
    turn_sync_.push_back(script);
    return -1;
}

void Entity::SetTurn(
  const Ogre::Degree& direction_to, Entity* entity, const TurnDirection turn_direction,
  const ActionType turn_type, const float seconds
){
    if (turn_type == AT_NONE){
        SetRotation(direction_to);
        return;
    }
    turn_direction_ = turn_direction;
    Ogre::Degree angle_start = GetRotation();
    Ogre::Degree angle_end = CalculateTurnAngle(angle_start, direction_to);
    turn_entity_ = entity;
    turn_direction_start_ = angle_start;
    turn_direction_end_ = angle_end;
    turn_type_ = turn_type;
    turn_seconds_ = seconds;
    turn_current_seconds_ = 0;
    turn_held_frames_ = (seconds > 0.0f) ? 2 : 0;
}

bool Entity::HoldTurnFrame(){
    if (turn_held_frames_ == 0) return false;
    -- turn_held_frames_;
    return true;
}

void Entity::UnsetTurn(){
    turn_type_ = AT_NONE;
    for (unsigned int i = 0; i < turn_sync_.size(); ++ i)
        ScriptManager::getSingleton().ContinueScriptExecution(turn_sync_[i]);
    turn_sync_.clear();
}

Ogre::Degree Entity::CalculateTurnAngle(const Ogre::Degree& start, const Ogre::Degree& end) const{
    Ogre::Degree ret = end;
    switch(turn_direction_){
        case TD_CLOCKWISE:
            if (end <= start) ret = end + Ogre::Degree(360);
            break;
        case TD_ANTICLOCKWISE:
            if (end >= start) ret = end - Ogre::Degree(360);
            break;
        case TD_CLOSEST:
            Ogre::Degree delta = end - start;
            delta = (delta < Ogre::Degree(0)) ? -delta : delta;
            if (delta > Ogre::Degree(180)){
                if (start < end) ret = end - Ogre::Degree(360);
                else ret = end + Ogre::Degree(360);
            }
        break;
    }
    return ret;
}

Ogre::Degree Entity::GetTurnDirectionStart() const{return turn_direction_start_;}

Ogre::Degree Entity::GetTurnDirectionEnd() const{return turn_direction_end_;}

ActionType Entity::GetTurnType() const{return turn_type_;}

float Entity::GetTurnSeconds() const{return turn_seconds_;}

void Entity::SetTurnCurrentSeconds(const float seconds){turn_current_seconds_ = seconds;}

float Entity::GetTurnCurrentSeconds() const{return turn_current_seconds_;}

void Entity::ScriptSetAnimationSpeed(const float speed){animation_speed_ = speed;}

const Ogre::String& Entity::GetDefaultAnimationName() const{return animation_default_;}

const Ogre::String& Entity::GetCurrentAnimationName() const{return animation_current_name_;}

Entity::AnimationState Entity::GetAnimationState() const{return animation_state_;}

Ogre::String Entity::GetAnimationName(const unsigned int) const{return "";}

void Entity::ScriptPlayAnimationIndex(const unsigned int index){
    const Ogre::String name = GetAnimationName(index);
    if (name.empty()){
        LOG_ERROR("There is no animation number " + std::to_string(index) + ".");
        return;
    }
    PlayAnimation(name, Entity::REQUESTED_ANIMATION, Entity::PLAY_DEFAULT, 0, -1);
}

void Entity::ScriptSetDefaultAnimationIndex(const unsigned int index){
    const Ogre::String name = GetAnimationName(index);
    if (name.empty()){
        LOG_ERROR("There is no animation number " + std::to_string(index) + ".");
        return;
    }
    animation_default_ = name;
}

void Entity::ScriptPlayAnimation(const char* name){
    PlayAnimation(Ogre::String(name), Entity::REQUESTED_ANIMATION, Entity::PLAY_DEFAULT, 0, -1);
}

void Entity::ScriptPlayAnimationStop(const char* name){
    PlayAnimation(Ogre::String(name), Entity::REQUESTED_ANIMATION, Entity::PLAY_ONCE, 0, -1);
}

void Entity::ScriptPlayAnimation(const char* name, const float start, const float end){
    PlayAnimation(
      Ogre::String(name), Entity::REQUESTED_ANIMATION, Entity::PLAY_DEFAULT, start, end
    );
}

void Entity::ScriptPlayAnimationStop(const char* name, const float start, const float end){
    PlayAnimation(Ogre::String(name), Entity::REQUESTED_ANIMATION, Entity::PLAY_ONCE, start, end);
}

float Entity::GetAnimationLength(const Ogre::String& animation) const{return 0.0f;}

float Entity::GetAnimationTime() const{return 0.0f;}

void Entity::ScriptPlayAnimationKeep(const char* animation){
    const Ogre::String name(animation);
    // This is DFANM, which starts nothing in the original: an animation that a script requested goes on
    // until it ends (a script that repeats DFANM in a loop, as the one that keeps a model in its default
    // animation does, cut them short and left the scripts that waited for them waiting for ever), and
    // one that is already shown is not started again. It is an animation of the model, not a requested
    // one, so nothing waits for it to end.
    if (animation_state_ == REQUESTED_ANIMATION && animation_play_type_ == PLAY_DEFAULT) return;
    if (animation_state_ == AUTO_ANIMATION && animation_current_name_ == name) return;
    const float start = (animation_current_name_ == name) ? GetAnimationTime() : 0.0f;
    PlayAnimation(name, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, start, -1);
}

unsigned int Entity::GetAnimationCount() const{return 0;}

bool Entity::HasAnimation(const Ogre::String& animation) const{return false;}

float Entity::ScriptGetAnimationLength(const char* animation) const{
    return GetAnimationLength(Ogre::String(animation));
}

void Entity::ScriptSetDefaultAnimation(const char* animation){
    animation_default_ = Ogre::String(animation);
}

void Entity::ScriptSetStandAnimation(const char* animation){
    animation_stand_ = Ogre::String(animation);
    animation_default_ = animation_stand_;
}

const Ogre::String& Entity::GetStandAnimationName() const{return animation_stand_;}

void Entity::ScriptSetWalkAnimation(const char* animation){move_animation_walk_ = animation;}

void Entity::ScriptSetRunAnimation(const char* animation){move_animation_run_ = animation;}

void Entity::ScriptStopAnimation(){
    // An animation that ends where it is and is played once holds that pose, and releases the
    // scripts that wait for it in the next update.
    animation_state_ = REQUESTED_ANIMATION;
    animation_play_type_ = PLAY_ONCE;
    animation_end_time_ = 0.0f;
}

int Entity::ScriptAnimationSync(){
    // An animation that has already finished is not waited for (ANIMW does nothing then). The model
    // goes back to its default animation, which loops, and waiting for it would take a whole cycle
    // of it: that is what made the pauses between the messages of the scenes with ANIME1 + ANIMW.
    if (animation_state_ != REQUESTED_ANIMATION) return 1;
    ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
    LOG_TRIVIAL(
      "Wait entity '" + name_ + "' animation for function '"
      + script.function + "' in script entity '" + script.entity + "'."
    );
    animation_sync_.push_back(script);
    return -1;
}

void Entity::SetCharacter(int char_id){
    if (char_id >= 0) is_character_ = true;
    else is_character_ = false;
    character_id_ = char_id;
}

bool Entity::IsCharacter(){return is_character_;}

int Entity::GetCharacterId(){return character_id_;}

bool Entity::IsLine(){return is_line_;}

Ogre::Degree Entity::GetDirectionToEntity(Entity* entity) const{
    Ogre::Vector3 current_point = GetPosition();
    Ogre::Vector3 direction_point = entity->GetPosition();
    Ogre::Vector2 up(0.0f, -1.0f);
    Ogre::Vector2 dir(direction_point.x - current_point.x, direction_point.y - current_point.y);
    // Angle between vectors
    Ogre::Degree angle(Ogre::Radian(SafeAcos(dir.dotProduct(up), dir.length() * up.length())));
    return (dir.x < 0) ? Ogre::Degree(360) - angle : angle;
}
