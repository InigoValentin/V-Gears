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
#include <OgreEntity.h>
#include <OgreRoot.h>
#include <OgreViewport.h>
#include "engine/graphics/CameraManager.h"
#include "engine/config/ConfigVar.h"
#include "engine/graphics/DebugDraw.h"
#include "engine/entity/EntityManager.h"
#include "engine/entity/EntityModel.h"
#include "common/Logger.h"
#include "engine/script/ScriptManager.h"
#include "engine/Timer.h"
#include "engine/ui/DialogsManager.h"

/**
 * Entity manager singleton.
 */
template<>EntityManager *Ogre::Singleton<EntityManager>::msSingleton = nullptr;

ConfigVar cv_debug_axis(
  "debug_axis", "Draw the grid, the axes and their rulers, in the units of the engine", "0"
);

// Declared in Entity.cpp.
extern ConfigVar cv_debug_entity;

const float EntityManager::SCENE_SCALE = 1.0f / 255.0f;

const unsigned int EntityManager::BATTLE_BACKGROUND_ID = 1000;

const unsigned int EntityManager::WORLD_MAP_BACKGROUND_ID = 1001;

float EntityManager::GetTriangleHeight(int triangle, float x, float y, float fallback) const{
    return movement_.GetTriangleHeight(triangle, x, y, fallback);
}

EntityManager::EntityManager():
    background_3d_(nullptr),
  player_entity_(nullptr),
  player_move_(Ogre::Vector3::ZERO),
  player_move_rotation_(0),
  player_lock_(false),
  player_run_(false),
  movement_(
    *this, walkmesh_, entity_, player_entity_, player_lock_, player_near_slip_line_, player_move_,
    [this](Entity* entity, const Ogre::Vector3& position){CheckTriggers(entity, position);}
  )
{
    LOG_TRIVIAL("EntityManager created.");
    scene_node_ = Ogre::Root::getSingleton().getSceneManager("Scene")
      ->getRootSceneNode()->createChildSceneNode("EntityManager");

    //grid_ = Ogre::Root::getSingleton().getSceneManager("Scene")
    //  ->createEntity("Grid", "system/grid.mesh");
    grid_ = Ogre::Root::getSingleton().getSceneManager("Scene")->createEntity("Grid", "grid.mesh");
    scene_node_->attachObject(grid_);
}

EntityManager::~EntityManager(){
    if (grid_ != nullptr) Ogre::Root::getSingleton().getSceneManager("Scene")->destroyEntity(grid_);
    Clear();
    Ogre::Root::getSingleton().getSceneManager("Scene")->getRootSceneNode()->removeAndDestroyChild(
      "EntityManager"
    );
    LOG_TRIVIAL("EntityManager destroyed.");
}

void EntityManager::UpdateBattle(){
    // The help of the field is in a screen that stays over the whole game.
    DrawFieldHelp(false);
    ScriptManager::getSingleton().Update(ScriptManager::BATTLE);
    if (background_3d_ != nullptr){
        background_3d_->Update();
        background_3d_->PlayAnimationContinue(background_3d_->GetDefaultAnimationName());
    }
    for (unsigned int i = 0; i < battle_entity_.size(); ++ i){
        battle_entity_[i]->Update();
        // Go back to the default animation, unless an animation has been requested. Requested
        // animations that are not looped go back to the default one by themselves when they end.
        if (battle_entity_[i]->GetAnimationState() != Entity::REQUESTED_ANIMATION){
            battle_entity_[i]->PlayAnimationContinue(battle_entity_[i]->GetDefaultAnimationName());
        }
    }
    //CameraManager::getSingleton().GetCurrentCamera()->roll(Ogre::Radian(0.01));
}

void EntityManager::UpdateWorld(){
    // The help of the field is in a screen that stays over the whole game.
    DrawFieldHelp(false);
    ScriptManager::getSingleton().Update(ScriptManager::ENTITY);
    for (Entity* entity : entity_){
        entity->Update();
    }
    player_move_ = Ogre::Vector3::ZERO;
    player_run_ = false;
}

void EntityManager::AddFieldOrWorldMapEntity(
  const Ogre::String& name, const Ogre::String& file_name, const Ogre::Vector3& position,
  const Ogre::Degree& rotation, const Ogre::Vector3& scale,
  const Ogre::Quaternion& root_orientation, const int index
){
    if (module_ != Module::FIELD){
        LOG_ERROR("Tried to add field or world Entity but the EntityManager is in battle mode.");
        return;
    }
    Ogre::SceneNode* node = scene_node_->createChildSceneNode("Model_" + name);
    EntityModel* entity = new EntityModel(name, file_name, node);
    entity->SetPosition(position);
    entity->SetRotation(rotation);
    entity->setScale(scale);
    entity->SetIndex(index);
    entity->setRootOrientation(root_orientation);
    // The models of a field are visible, solid and talkable until a script changes it (VISI 0,
    // SOLID 1, TLKON 1). Many entities, such as the doors of mds6_2 or the people of mrkt2, are
    // never turned on by a script. Setting a position doesn't turn them on.
    entity->SetVisible(true);
    entity->SetSolid(true);
    entity->SetTalkable(true);
    entity_.push_back(entity);
    ScriptManager::getSingleton().AddEntity(ScriptManager::ENTITY, entity->GetName(), entity);
}

EntityModel* EntityManager::AddWorldMapEntity(
  const Ogre::String& name, const Ogre::String& file_name,
  const Ogre::Vector3& position, const Ogre::Degree& rotation,
  const Ogre::Vector3& scale, const Ogre::String& resource_group
){
    if (!IsWorldModule()){
        LOG_ERROR("Tried to add a world-map entity outside world-map mode.");
        return nullptr;
    }
    if (GetEntity(name) != nullptr){
        LOG_ERROR("Tried to add duplicate world-map entity '" + name + "'.");
        return nullptr;
    }

    Ogre::SceneNode* node = scene_node_->createChildSceneNode("Model_" + name);
    EntityModel* entity = new EntityModel(name, file_name, node, resource_group);
    entity->SetPosition(position);
    entity->SetRotation(rotation);
    entity->setScale(scale);
    entity->SetVisible(true);
    entity_.push_back(entity);
    ScriptManager::getSingleton().AddEntity(ScriptManager::ENTITY, entity->GetName(), entity);
    return entity;
}

EntityModel* EntityManager::CreateModel(
  const Ogre::String& name, const Ogre::String& file_name, Ogre::SceneNode* node
){
    try{
        return new EntityModel(name, file_name, node);
    }
    catch (...){
        // Or the name of the node could not be used again.
        node->removeAndDestroyAllChildren();
        scene_node_->removeAndDestroyChild(node->getName());
        throw;
    }
}

void EntityManager::AddBattleEntity(
  const Ogre::String& name, const Ogre::String& file_name, const Ogre::Vector3& position,
  const Ogre::Degree& rotation, const Ogre::Vector3& scale,
  const Ogre::Quaternion& root_orientation, const int index
){
    if (module_ != Module::BATTLE){
        LOG_ERROR("Tried to add battle Entity but the EntityManager is not in battle mode.");
        return;
    }
    Ogre::SceneNode* node = scene_node_->createChildSceneNode("Battle_" + name);
    // Battle models must be reoriented.
    node->setOrientation(root_orientation);
    EntityModel* entity = CreateModel(name, file_name, node);
    entity->SetPosition(position);
    entity->SetRotation(rotation);
    entity->setScale(scale);
    entity->SetIndex(index);
    entity->SetVisible(true);
    battle_entity_.push_back(entity);
    ScriptManager::getSingleton().AddEntity(ScriptManager::BATTLE, entity->GetName(), entity);

    /*std::cout << "BATTLE ANIMATIONS FOR " << name << std::endl;
    const std::map<Ogre::String, Ogre::AnimationState*>& anims
      = entity->GetModel()->getAllAnimationStates()->getAnimationStates();
    int size = anims.size();
    std::cout << "    " << std::to_string(size) << " TOTAL " << std::endl;
    for (auto anim = anims.begin(); anim != anims.end(); ++ anim){
        std::cout << "    - " << anim->first << ", " << anim->second << std::endl;
    }*/

    /* Animations have the following names:
     *  XX_00,
     *  XX_01,
     *  XX_02,
     *  ...
     * where XX is the first two characters of file_name, without the path.
     */
    Ogre::String anim = file_name.substr(file_name.find_last_of("/\\") + 1).substr(0, 2) + "_00";
    //std::cout << "    Playing " << anim << std::endl;
    entity->ScriptSetDefaultAnimation(anim.c_str());


}

void EntityManager::RemoveBattleEntity(const Ogre::String& name){
    if (module_ != Module::BATTLE) return;
    for (auto it = battle_entity_.begin(); it != battle_entity_.end(); ++ it){
        Entity* entity = *it;
        if (entity->GetName() != name) continue;
        ScriptManager::getSingleton().RemoveEntity(ScriptManager::BATTLE, name);
        battle_entity_.erase(it);
        // The entity is not deleted, as its destructor would destroy the model again, like in
        // ClearBattle. So what the model holds (a weapon) has to be destroyed here.
        entity->ScriptAttachModel("", -1, 0.0f, 0.0f, 0.0f);
        Ogre::Root::getSingleton().getSceneManager("Scene")->destroyEntity(name);
        scene_node_->removeAndDestroyChild("Battle_" + name);
        entity->ReleaseResources();
        return;
    }
}

void EntityManager::RemoveWorldMapEntity(const Ogre::String& name){
    if (!IsWorldModule()) return;
    for (auto it = entity_.begin(); it != entity_.end(); ++ it){
        Entity* entity = *it;
        if (entity->GetName() != name) continue;
        if (entity == player_entity_) return;
        ScriptManager::getSingleton().RemoveEntity(ScriptManager::ENTITY, name);
        entity_.erase(it);
        // The destructor of the model destroys it.
        delete entity;
        scene_node_->removeAndDestroyChild("Model_" + name);
        return;
    }
}

void EntityManager::SetBackground3D(const Ogre::String& name, const Ogre::String& file_name){
    if (IsFieldModule()){
        LOG_ERROR("Tried to add a 3D background while the EntityManager is in field mode.");
        return;
    }
    Ogre::SceneNode* node = scene_node_->createChildSceneNode("bg_" + name);
    background_3d_ = CreateModel(name, file_name, node);
    background_3d_->SetPosition(Ogre::Vector3(0, 0, 0));
    background_3d_->SetRotation(Ogre::Degree(0));
    background_3d_->setScale(Ogre::Vector3(SCENE_SCALE, SCENE_SCALE, SCENE_SCALE));
    background_3d_->SetIndex(IsBattleModule() ? BATTLE_BACKGROUND_ID : WORLD_MAP_BACKGROUND_ID);
    background_3d_->SetVisible(true);
    // Backgrounds must be reoriented.
    node->setOrientation(1, 1, 0, 0);
    // Probably don't need a script for the 3d background.
    /*ScriptManager::getSingleton().AddEntity(
      ScriptManager::BATTLE, background_3d_->GetName(), background_3d_
    );*/
}

namespace{

    /// Name of a ruler mark: the axis and the value with two digits, like "X:05" or "Z:-10".
    Ogre::String RulerLabel(const char axis, const int value){
        Ogre::String digits = std::to_string(std::abs(value));
        if (digits.size() < 2) digits = "0" + digits;
        return Ogre::String(1, axis) + ":" + (value < 0 ? "-" : "") + digits;
    }

}

void EntityManager::DrawAxes(){
    // The axes go as far as the grid, in both directions, with a mark every 5 units.
    const int extent = 25;
    const int step = 5;
    const Ogre::ColourValue colours[3] = {
      Ogre::ColourValue(1.0f, 0.3f, 0.3f, 1.0f), Ogre::ColourValue(0.3f, 1.0f, 0.3f, 1.0f),
      Ogre::ColourValue(0.4f, 0.5f, 1.0f, 1.0f)
    };
    const char names[3] = {'X', 'Y', 'Z'};
    DEBUG_DRAW.SetScreenSpace(true);
    DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.CENTER);
    DEBUG_DRAW.SetFadeDistance(40, 60);
    for (int axis = 0; axis < 3; ++ axis){
        Ogre::Vector3 direction = Ogre::Vector3::ZERO;
        direction[axis] = 1;
        DEBUG_DRAW.SetColour(colours[axis]);
        DEBUG_DRAW.Line3d(direction * static_cast<float>(-extent), direction * static_cast<float>(extent));
        for (int value = -extent; value <= extent; value += step){
            if (value == 0) continue;
            DEBUG_DRAW.Text(direction * static_cast<float>(value), 0, 0, RulerLabel(names[axis], value));
        }
    }
    // The origin.
    DEBUG_DRAW.SetColour(Ogre::ColourValue::White);
    DEBUG_DRAW.Text(Ogre::Vector3::ZERO, 0, -12, "0:0:0");
}

void EntityManager::DrawEntityList(){
    if (cv_debug_entity.GetI() < 2) return;
    struct Row{
        Ogre::String text;
        Ogre::ColourValue colour;
        float distance;
        Ogre::String name;
    };
    std::vector<Row> rows;
    const std::vector<Entity*>& entities = (module_ == Module::BATTLE) ? battle_entity_ : entity_;
    for (Entity* entity : entities){
        if (entity->IsDebugHidden()) continue;
        Row row;
        row.name = entity->GetName();
        // A battle has no player to measure the distance from.
        const bool has_distance = player_entity_ != nullptr && module_ != Module::BATTLE;
        row.distance = has_distance
          ? entity->GetPosition().distance(player_entity_->GetPosition()) : 0.0f;
        row.colour = entity->GetDebugColour(entity == player_entity_);
        row.text = row.name + "  ";
        if (has_distance) row.text += Ogre::StringConverter::toString(row.distance, 1) + "  ";
        row.text += entity->GetDebugDetails();
        rows.push_back(row);
    }
    // Closest to the player first. In a battle, in alphabetical order.
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b){
        return (a.distance != b.distance) ? a.distance < b.distance : a.name < b.name;
    });

    const size_t max_rows = 40;
    const float line_height = 14.0f;
    const float padding = 4.0f;
    const float max_width = DEBUG_DRAW.ScreenWidth() * 0.45f;
    const size_t shown = std::min(rows.size(), max_rows);
    float width = DEBUG_DRAW.TextWidth("ENTITIES (" + std::to_string(rows.size()) + ")");
    for (size_t i = 0; i < shown; ++ i){
        // Cut the rows that are too wide.
        while (rows[i].text.size() > 4 && DEBUG_DRAW.TextWidth(rows[i].text) > max_width)
            rows[i].text.resize(rows[i].text.size() - 4), rows[i].text += "...";
        width = std::max(width, DEBUG_DRAW.TextWidth(rows[i].text));
    }
    Ogre::String more;
    if (rows.size() > shown){
        more = "... " + std::to_string(rows.size() - shown) + " more";
        width = std::max(width, DEBUG_DRAW.TextWidth(more));
    }
    const size_t lines = 1 + shown + (more.empty() ? 0 : 1);
    const float right = DEBUG_DRAW.ScreenWidth() - 10.0f;
    const float top = 34.0f;
    DEBUG_DRAW.SetScreenSpace(true);
    DEBUG_DRAW.SetColour(Ogre::ColourValue(0.0f, 0.0f, 0.0f, 0.6f));
    DEBUG_DRAW.Quad(
      right - width - padding, top - padding, right + padding, top - padding,
      right + padding, top + line_height * lines, right - width - padding, top + line_height * lines
    );
    DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.RIGHT);
    float y = top;
    DEBUG_DRAW.SetColour(Ogre::ColourValue(0.0f, 0.8f, 0.8f, 1.0f));
    DEBUG_DRAW.Text(right, y, "ENTITIES (" + std::to_string(rows.size()) + ")");
    y += line_height;
    for (size_t i = 0; i < shown; ++ i){
        DEBUG_DRAW.SetColour(rows[i].colour);
        DEBUG_DRAW.Text(right, y, rows[i].text);
        y += line_height;
    }
    if (!more.empty()){
        DEBUG_DRAW.SetColour(Ogre::ColourValue(0.6f, 0.6f, 0.6f, 1.0f));
        DEBUG_DRAW.Text(right, y, more);
    }
}

void EntityManager::UpdateDebug(){
    // Only the world map fades the debug text with the distance to the camera.
    DEBUG_DRAW.SetFadeEnabled(module_ == Module::WORLD);
    grid_->setVisible(cv_debug_axis.GetB());
    if (cv_debug_axis.GetB()) DrawAxes();
    if (module_ == Module::BATTLE){
        if (background_3d_ != nullptr) background_3d_->UpdateDebug(false);
        // The entities of the field are hidden during the battle, and so are their debug shapes.
        for (unsigned int i = 0; i < entity_.size(); ++ i) entity_[i]->HideDebugShapes();
        for (unsigned int i = 0; i < battle_entity_.size(); ++ i)
            battle_entity_[i]->UpdateDebug(false);
        DrawEntityList();
    }
    else{
        for (unsigned int i = 0; i < entity_.size(); ++ i)
            entity_[i]->UpdateDebug(entity_[i] == player_entity_);
        DrawEntityList();
        // The triggers and the points write their names near the player only.
        Ogre::Vector3 player_position;
        const Ogre::Vector3* player_position_ptr = nullptr;
        float reach = 0;
        if (player_entity_ != nullptr){
            player_position = player_entity_->GetPosition();
            player_position_ptr = &player_position;
            reach = EntityTriggers::Reach(player_entity_->GetSolidRadius());
        }
        for (unsigned int i = 0; i < entity_triggers_.size(); ++ i)
            entity_triggers_[i]->UpdateDebug(player_position_ptr, reach);
        for (unsigned int i = 0; i < entity_points_.size(); ++ i)
            entity_points_[i]->UpdateDebug(player_position_ptr);
        if (player_entity_ != nullptr)
            walkmesh_.UpdateDebug(player_entity_->GetMoveTriangleId(), player_entity_->GetPosition());
        else walkmesh_.UpdateDebug();
        background_2d_.UpdateDebug();
    }
}

void EntityManager::OnResize(){background_2d_.OnResize();}

void EntityManager::ClearField(){
    encounters_.Clear();
    player_speed_scale_ = 1.0f;
    background_movie_ = false;
    // The background is drawn again in the next field.
    if (field_display_hidden_) background_2d_.Show();
    field_display_hidden_ = false;
    movie_player_.ScriptSetLock(false);
    entities_hidden_by_battle_.clear();
    triggers_.ClearContacts();
    walkmesh_.Clear();
    background_2d_.Clear();
    screen_fade_.Clear();
    player_near_slip_line_ = false;
    DialogsManager::getSingleton().Clear();
    for (unsigned int i = 0; i < entity_.size(); ++ i){
        ScriptManager::getSingleton().RemoveEntity(ScriptManager::ENTITY, entity_[i]->GetName());
        delete entity_[i];
    }
    entity_.clear();
    player_entity_ = nullptr;
    player_move_ = Ogre::Vector3::ZERO;
    player_move_rotation_ = 0;
    player_lock_ = false;
    for (unsigned int i = 0; i < entity_triggers_.size(); ++ i){
        ScriptManager::getSingleton().RemoveEntity(
          ScriptManager::ENTITY, entity_triggers_[i]->GetName()
        );
        delete entity_triggers_[i];
    }
    entity_triggers_.clear();
    field_arrows_.clear();
    field_pointer_hidden_ = false;
    for (unsigned int i = 0; i < entity_points_.size(); ++ i) delete entity_points_[i];
    entity_points_.clear();
    for (unsigned int i = 0; i < entity_scripts_.size(); ++ i)
        ScriptManager::getSingleton().RemoveEntity(ScriptManager::ENTITY, entity_scripts_[i]);
    scene_node_->removeAndDestroyAllChildren();
}

void EntityManager::ClearBattle(){
    for (unsigned int i = 0; i < battle_entity_.size(); ++ i){
        ScriptManager::getSingleton().RemoveEntity(
          ScriptManager::ENTITY, battle_entity_[i]->GetName()
        );
        // The model held in a bone (a weapon) is another Ogre entity, and the next battle creates
        // one with the same name.
        battle_entity_[i]->ScriptAttachModel("", -1, 0.0f, 0.0f, 0.0f);
        Ogre::Root::getSingleton().getSceneManager("Scene")->destroyEntity(
          battle_entity_[i]->GetName()
        );
        scene_node_->removeAndDestroyChild("Battle_" + battle_entity_[i]->GetName());
    }
    battle_entity_.clear();
    if (background_3d_ != nullptr){
        Ogre::Root::getSingleton().getSceneManager("Scene")->destroyEntity(
          "bg_" + background_3d_->GetName()
        );
        /*ScriptManager::getSingleton().RemoveEntity(
          ScriptManager::ENTITY, background_3d_->GetName()
        );*/
        scene_node_->getChild("bg_" + background_3d_->GetName())->removeAllChildren();
        scene_node_->removeAndDestroyChild("bg_" + background_3d_->GetName());
        Ogre::Root::getSingleton().getSceneManager("Scene")->destroyEntity(
          background_3d_->GetName()
        );
        background_3d_ = nullptr;
    }
}

void EntityManager::ClearWorld(){
    walkmesh_.Clear();
    for (Entity* entity : entity_){
        ScriptManager::getSingleton().RemoveEntity(ScriptManager::ENTITY, entity->GetName());
        delete entity;
    }
    entity_.clear();
    player_entity_ = nullptr;
    player_move_ = Ogre::Vector3::ZERO;
    player_move_rotation_ = 0;
    player_lock_ = false;
    player_run_ = false;
    for (EntityTrigger* trigger : entity_triggers_){
        ScriptManager::getSingleton().RemoveEntity(ScriptManager::ENTITY, trigger->GetName());
        delete trigger;
    }
    entity_triggers_.clear();
    for (EntityPoint* point : entity_points_) delete point;
    entity_points_.clear();
    for (const Ogre::String& script : entity_scripts_){
        ScriptManager::getSingleton().RemoveEntity(ScriptManager::ENTITY, script);
    }
    entity_scripts_.clear();
    scene_node_->removeAndDestroyAllChildren();
}

Walkmesh* EntityManager::GetWalkmesh(){return &walkmesh_;}

bool EntityManager::IsWorldPositionBlocked(
  const Entity* moving_entity, const Ogre::Vector3& position
) const{
    if (!IsWorldModule() || moving_entity == nullptr) return false;

    for (const Entity* other : entity_){
        if (other == moving_entity || !other->IsSolid()) continue;

        const Ogre::Vector3 other_position = other->GetPosition();
        const Ogre::Real dx = position.x - other_position.x;
        const Ogre::Real dz = position.z - other_position.z;
        const Ogre::Real radius = moving_entity->GetSolidRadius() + other->GetSolidRadius();
        if (dx * dx + dz * dz >= radius * radius) continue;

        const Ogre::Real moving_top = position.y + moving_entity->GetHeight();
        const Ogre::Real other_top = other_position.y + other->GetHeight();
        if (position.y < other_top && other_position.y < moving_top) return true;
    }
    return false;
}

Background2D* EntityManager::GetBackground2D(){return &background_2d_;}

ScreenFade* EntityManager::GetScreenFade(){return &screen_fade_;}

MoviePlayer* EntityManager::GetMoviePlayer(){return &movie_player_;}

void EntityManager::AddEntity(
  const Ogre::String& name, const Ogre::String& file_name,
  const Ogre::Vector3& position, const Ogre::Degree& rotation, int index
){
    AddEntity(
      name, file_name, position, rotation,
      Ogre::Vector3::UNIT_SCALE, Ogre::Quaternion::IDENTITY, index
    );
}

void EntityManager::AddEntity(
  const Ogre::String& name, const Ogre::String& file_name, const Ogre::Vector3& position,
  const Ogre::Degree& rotation, const Ogre::Vector3& scale,
  const Ogre::Quaternion& root_orientation, const int index
){
    if (IsBattleModule())
        AddBattleEntity(name, file_name, position, rotation, scale, root_orientation, index);
    else
        AddFieldOrWorldMapEntity(
          name, file_name, position, rotation, scale, root_orientation, index
        );
}

void EntityManager::ScriptAddEntity(
  const char* name, const char* file_name,
  const float x, const float y, const float z, const float rotation, int index
){AddEntity(name, file_name, Ogre::Vector3(x, y, z), Ogre::Degree(rotation), index);}

void EntityManager::AddEntityTrigger(
  const Ogre::String& name,
  const Ogre::Vector3& point1, const Ogre::Vector3& point2, const bool enabled,
  const int background_behavior, const int background_area, const int background_state
){
    if (IsBattleModule()){
        LOG_WARNING("Tried to add an entity trigger but the EntityManager is in battle mode.");
        return;
    }
    EntityTrigger* trigger = new EntityTrigger(name);
    trigger->SetPoints(point1, point2);
    trigger->SetEnabled(enabled);
    if (background_behavior >= 0)
        trigger->SetBackground(background_area, background_state, background_behavior);
    entity_triggers_.push_back(trigger);
    ScriptManager::getSingleton().AddEntity(ScriptManager::ENTITY, trigger->GetName(), nullptr);
}

void EntityManager::AddEntityPoint(
  const Ogre::String& name, const Ogre::Vector3& position, const float rotation
){
    if (IsBattleModule()){
        LOG_WARNING("Tried to add an entity point but the EntityManager is in battle mode.");
        return;
    }
    EntityPoint* entity_point = new EntityPoint(name);
    entity_point->SetPosition(position);
    entity_point->SetRotation(rotation);
    entity_points_.push_back(entity_point);
}

void EntityManager::AddEntityScript(const Ogre::String& name){
    // TODO: Should call to this be prevented while in battle mode?
    entity_scripts_.push_back(name);
    ScriptManager::getSingleton().AddEntity(ScriptManager::ENTITY, name, nullptr);
}

void EntityManager::ScriptAddEntityScript(const char* name){AddEntityScript(name);}

Entity* EntityManager::GetEntity(const Ogre::String& name) const{
    if (IsBattleModule()){
        for (unsigned int i = 0; i < battle_entity_.size(); ++ i)
            if (battle_entity_[i]->GetName() == name) return battle_entity_[i];
    }
    else{
        for (unsigned int i = 0; i < entity_.size(); ++ i)
            if (entity_[i]->GetName() == name) return entity_[i];
    }
    return nullptr;
}

Entity* EntityManager::GetEntityFromIndex(const int index) const{
    if (IsBattleModule()){
        if (background_3d_ != nullptr && background_3d_->GetIndex() == index)
            return background_3d_;
        for (unsigned int i = 0; i < battle_entity_.size(); ++ i)
            if (battle_entity_[i]->GetIndex() == index) return battle_entity_[i];
    }
    else{
        for (unsigned int i = 0; i < entity_.size(); ++ i)
            if (entity_[i]->GetIndex() == index) return entity_[i];
    }
    return nullptr;
}

Entity* EntityManager::GetEntityFromCharacterId(const int id) const{
    if (IsBattleModule()){
        for (unsigned int i = 0; i < battle_entity_.size(); ++ i)
            if (battle_entity_[i]->IsCharacter() && battle_entity_[i]->GetCharacterId() == id)
                return battle_entity_[i];
    }
    else{
        for (unsigned int i = 0; i < entity_.size(); ++ i)
            if (entity_[i]->IsCharacter() && entity_[i]->GetCharacterId() == id) return entity_[i];
    }
    return nullptr;
}

Entity* EntityManager::ScriptGetEntity(const char* name) const{
    return GetEntity(Ogre::String(name));
}

EntityPoint* EntityManager::ScriptGetEntityPoint(const char* name) const{
    for (unsigned int i = 0; i < entity_points_.size(); ++ i)
        if (entity_points_[i]->GetName() == name) return entity_points_[i];
    return nullptr;
}

void EntityManager::HideFieldEntities(){
    entities_hidden_by_battle_.clear();
    for (Entity* entity : entity_){
        if (entity->IsVisible()){
            entities_hidden_by_battle_.push_back(entity);
            entity->SetVisible(false);
        }
    }
}

void EntityManager::ScriptSetPlayerSpeedScale(const float scale){player_speed_scale_ = scale;}

void EntityManager::ScriptSetBackgroundMovie(const bool movie){
    background_movie_ = movie;
    player_speed_scale_ = movie ? 1.5f : 1.0f;
}

void EntityManager::ScriptSetFieldDisplay(const bool show){
    if (!IsFieldModule() || show == !field_display_hidden_) return;
    field_display_hidden_ = !show;
    if (show){
        ShowFieldEntities();
        background_2d_.Show();
    }
    else{
        HideFieldEntities();
        background_2d_.Hide();
    }
}

void EntityManager::ShowFieldEntities(){
    // Only the ones that still exist: the field could have been changed during the battle.
    for (Entity* hidden : entities_hidden_by_battle_){
        if (std::find(entity_.begin(), entity_.end(), hidden) != entity_.end()) hidden->SetVisible(true);
    }
    entities_hidden_by_battle_.clear();
}

void EntityManager::SetEntityToCharacter(const char* entity_name, unsigned int char_id){
    if (IsBattleModule()){
        for (unsigned int i = 0; i < battle_entity_.size(); ++ i){
            if (battle_entity_[i]->GetName() == entity_name){
                battle_entity_[i]->SetCharacter(char_id);
                return;
            }
        }
    }
    else{
        for (unsigned int i = 0; i < entity_.size(); ++ i){
            if (entity_[i]->GetName() == entity_name){
                entity_[i]->SetCharacter(char_id);
                return;
            }
        }
    }
    LOG_WARNING(
      "Unabe to assigne character ID " + std::to_string(char_id) + " to entity '" + entity_name
      + "'. No entity by that name exists."
    );
}

float EntityManager::GetEncounterMultiplier() const{return FieldEncounters::GetMultiplier();}

bool EntityManager::IsDebugEncounters() const{return FieldEncounters::IsDebug();}

void EntityManager::SetRandomEncounters(bool active){encounters_.SetActive(active);}

void EntityManager::ClearEncounterTables(){encounters_.Clear();}

void EntityManager::AddEncounterTable(
  const int id, const int rate, const std::vector<std::pair<int, int>>& battles,
  const std::vector<std::pair<int, int>>& specials
){
    encounters_.AddTable(id, rate, battles, specials);
}

void EntityManager::ScriptSetEncounterTable(const int id){encounters_.SetTable(id);}

int EntityManager::ScriptRollEncounterBattle() const{return encounters_.RollBattle();}

void EntityManager::ScriptSetLine(
  const char* name, const float x1, const float y1, const float z1, const float x2, const float y2,
  const float z2
){
    for (EntityTrigger* trigger : entity_triggers_){
        if (trigger->GetName() == name){
            trigger->SetPoints(Ogre::Vector3(x1, y1, z1), Ogre::Vector3(x2, y2, z2));
            return;
        }
    }
}

void EntityManager::CheckTriggers(Entity* entity, const Ogre::Vector3& position){
    if (IsBattleModule()){
        LOG_WARNING("Tried to check for triggers, but the EntityManager is in battle mode");
        return;
    }
    // Only the player triggers the lines.
    if (entity != player_entity_ || !entity->IsSolid() || player_lock_) return;
    triggers_.CheckLines(entity, position, entity_triggers_);
    player_near_slip_line_ = EntityTriggers::NearSlipLine(entity, entity_triggers_);
}

void EntityManager::CheckEntityInteract(){
    if (IsBattleModule()){
        LOG_WARNING(
          "Tried to check for entity interaction, but the EntityManager is in battle mode"
        );
        return;
    }
    if (player_entity_ == nullptr || player_lock_ || !player_entity_->IsSolid()) return;
    triggers_.Interact(player_entity_, entity_, IsWorldModule());
}
