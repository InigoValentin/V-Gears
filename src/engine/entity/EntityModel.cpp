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

#include <iostream>
#include <algorithm>
#include <map>
#include <cmath>
#include <vector>
#include <OgreEntity.h>
#include <OgreMesh.h>
#include <OgreSubMesh.h>
#include <OgreSubEntity.h>
#include <OgreBone.h>
#include <OgreSkeletonInstance.h>
#include <OgreMatrix3.h>
#include <OgreMaterialManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreRoot.h>
#include <OgreTextureManager.h>
#include <OgreHardwarePixelBuffer.h>
#ifdef __ANDROID__
#include <OgreShaderGenerator.h>
#endif
#include "engine/entity/EntityModel.h"
#include "engine/entity/EntityManager.h"
#include "common/Logger.h"
#include "engine/Timer.h"
#include "engine/entity/Glint.h"
#include "engine/script/ScriptManager.h"
#include "engine/graphics/MoviePlayer.h"

namespace{

    /**
     * Makes the shaders of a material be made again from its current state.
     *
     * Where the materials are drawn with generated shaders (Android), the shader of a material is made the first time
     * it is drawn, and a later change of the blending or the opacity doesn't reach it: the material of a model that was
     * already drawn kept its first look. Removing the generated technique makes it be made again when it is needed. In
     * the other platforms the materials are used as they are, and this does nothing.
     *
     * @param[in] material The material that was changed.
     */
    void RefreshShaders(const Ogre::MaterialPtr& material){
#ifdef __ANDROID__
        if (material == nullptr || Ogre::RTShader::ShaderGenerator::getSingletonPtr() == nullptr) return;
        Ogre::RTShader::ShaderGenerator::getSingleton().removeAllShaderBasedTechniques(
          material->getName(), material->getGroup()
        );
#else
        (void) material;
#endif
    }

    /**
     * Makes the lights of the scene shade the colours of the vertices of a model, instead of adding white to them.
     *
     * The materials of the models take the ambient colour from the vertices, and leave the diffuse one white: the
     * faces that look toward a light became whiter, whatever their colour was. With the diffuse colour from the
     * vertices too, a face shows its colour fully lit at most.
     *
     * @param[in] entity The model.
     */
    void ShadeVertexColours(Ogre::Entity* entity){
        if (entity == nullptr) return;
        for (unsigned int s = 0; s < entity->getNumSubEntities(); ++ s){
            const Ogre::MaterialPtr& material = entity->getSubEntity(s)->getMaterial();
            if (material == nullptr) continue;
            for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
                Ogre::Technique* technique = material->getTechnique(t);
                for (unsigned short p = 0; p < technique->getNumPasses(); ++ p){
                    Ogre::Pass* pass = technique->getPass(p);
                    const Ogre::TrackVertexColourType tracking = pass->getVertexColourTracking();
                    if (pass->getLightingEnabled() && (tracking & Ogre::TVC_AMBIENT) != 0)
                        pass->setVertexColourTracking(tracking | Ogre::TVC_DIFFUSE);
                }
            }
        }
    }
}

EntityModel::EntityModel(
  const Ogre::String& name, const Ogre::String file_name, Ogre::SceneNode* node,
  const Ogre::String& resource_group
): Entity(name, node), animation_current_(nullptr)
{
    Ogre::SceneManager* scene_manager;
  Ogre::String res_group = resource_group;
  if (res_group.empty()){
    switch(EntityManager::getSingleton().GetModule()){
      case Manager::BATTLE:
        res_group = "BATTLE_MODELS";
        break;
      case Manager::WORLD:
        res_group = "WORLD_MODELS";
        break;
      case Manager::FIELD:
      default:
        res_group = "FIELD_MODELS";
    }
    }
    scene_manager = Ogre::Root::getSingleton().getSceneManager("Scene");
    resource_group_ = res_group;
    model_ = scene_manager->createEntity(name_, file_name, res_group);
    ShadeVertexColours(model_);
    model_->setVisible(false);
    PlayAnimation(animation_default_, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, 0, -1);
    model_node_->attachObject(model_);
}

EntityModel::~EntityModel(){
    ScriptAttachModel("", -1, 0.0f, 0.0f, 0.0f);
    Ogre::Root::getSingleton().getSceneManager("Scene")->destroyEntity(model_);
    // The materials made for this model go with it, or the next model with the same name would
    // take them as they were left.
    ReleaseResources();
}

void EntityModel::Update(){
    if (animation_auto_play_ == true) UpdateAnimation(Timer::getSingleton().GetGameTimeDelta());
    UpdateBlinking(Timer::getSingleton().GetGameTimeDelta());
    UpdateColourFade(Timer::getSingleton().GetGameTimeDelta());
    UpdateShine(Timer::getSingleton().GetGameTimeDelta());
    Entity::Update();
}

void EntityModel::SetVisible(const bool visible){
    model_->setVisible(visible);
    if (attached_model_ != nullptr) attached_model_->setVisible(visible);
}

bool EntityModel::IsVisible() const{return model_->isVisible();}

float EntityModel::GetAnimationTime() const{
    return animation_current_ != nullptr ? animation_current_->getTimePosition() : 0.0f;
}

float EntityModel::GetAnimationLength(const Ogre::String& animation) const{
    Ogre::AnimationStateSet* states = model_->getAllAnimationStates();
    if (states == nullptr || states->hasAnimationState(animation) == false) return 0.0f;
    return states->getAnimationState(animation)->getLength();
}

unsigned int EntityModel::GetAnimationCount() const{
    Ogre::AnimationStateSet* states = model_->getAllAnimationStates();
    if (states == nullptr) return 0;
    return states->getAnimationStates().size();
}

Ogre::String EntityModel::GetAnimationName(const unsigned int index) const{
    Ogre::SkeletonInstance* skeleton = model_->getSkeleton();
    if (skeleton == nullptr || index >= skeleton->getNumAnimations()) return "";
    return skeleton->getAnimation(index)->getName();
}

Ogre::Entity* EntityModel::GetModel(){return model_;}

Ogre::MaterialPtr EntityModel::OwnMaterial(Ogre::SubEntity* sub_entity){
    Ogre::MaterialPtr material = sub_entity->getMaterial();
    if (std::find(own_materials_.begin(), own_materials_.end(), material->getName()) == own_materials_.end()){
        const Ogre::String own_name = material->getName() + "/" + name_;
        Ogre::MaterialPtr own = Ogre::MaterialManager::getSingleton().getByName(own_name, material->getGroup());
        if (own == nullptr) own = material->clone(own_name);
        own_materials_.push_back(own_name);
        original_materials_.emplace_back(sub_entity, material);
        sub_entity->setMaterial(own);
        material = own;
    }
    return material;
}

void EntityModel::ScriptSetTexture(const char* texture){
    const Ogre::String image(texture);
    Ogre::String group;
    if (Ogre::ResourceGroupManager::getSingleton().resourceExists("BATTLE_MODELS", image)) group = "BATTLE_MODELS";
    else if (Ogre::ResourceGroupManager::getSingleton().resourceExists("IMAGES", image)) group = "IMAGES";
    else{
        LOG_WARNING("Image '" + image + "' for the model '" + name_ + "' doesn't exist.");
        return;
    }
    Ogre::TexturePtr loaded = Ogre::TextureManager::getSingleton().load(image, group);
    for (unsigned int s = 0; s < model_->getNumSubEntities(); ++ s){
        Ogre::MaterialPtr material = OwnMaterial(model_->getSubEntity(s));
        for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
            Ogre::Technique* technique = material->getTechnique(t);
            for (unsigned short p = 0; p < technique->getNumPasses(); ++ p){
                Ogre::Pass* pass = technique->getPass(p);
                pass->removeAllTextureUnitStates();
                pass->createTextureUnitState()->setTexture(loaded);
                pass->setLightingEnabled(false);
            }
        }
        RefreshShaders(material);
    }
}

std::tuple<float, float, float> EntityModel::ScriptGetBonePosition(const int bone){
    Ogre::SkeletonInstance* skeleton = model_->getSkeleton();
    const Ogre::String name = "bone" + std::to_string(bone);
    if (skeleton == nullptr || !skeleton->hasBone(name)) return std::make_tuple(0.0f, 0.0f, 0.0f);
    // Bring the skeleton to the current frame of the animation.
    model_->_updateAnimation();
    const Ogre::Vector3 position
      = model_->_getParentNodeFullTransform() * skeleton->getBone(name)->_getDerivedPosition();
    return std::make_tuple(position.x, position.y, position.z);
}

std::tuple<float, float, float> EntityModel::ScriptGetBoneEnd(const int bone, const float length){
    Ogre::SkeletonInstance* skeleton = model_->getSkeleton();
    const Ogre::String name = "bone" + std::to_string(bone);
    if (skeleton == nullptr || !skeleton->hasBone(name)) return std::make_tuple(0.0f, 0.0f, 0.0f);
    // Bring the skeleton to the current frame of the animation.
    model_->_updateAnimation();
    Ogre::Bone* node = skeleton->getBone(name);
    // The bones go along their Y axis, where their children are placed.
    const Ogre::Vector3 end = node->_getDerivedPosition()
      + node->_getDerivedOrientation() * (node->_getDerivedScale() * Ogre::Vector3(0, length, 0));
    const Ogre::Vector3 position = model_->_getParentNodeFullTransform() * end;
    return std::make_tuple(position.x, position.y, position.z);
}

bool EntityModel::ScriptAttachModel(
  const char* model, const int bone, const float rx, const float ry, const float rz
){
    Ogre::SceneManager* scene_manager = Ogre::Root::getSingleton().getSceneManager("Scene");
    if (attached_model_ != nullptr){
        model_->detachObjectFromBone(attached_model_);
        scene_manager->destroyEntity(attached_model_);
        attached_model_ = nullptr;
    }
    const Ogre::String file(model);
    if (file.empty()) return true;
    Ogre::SkeletonInstance* skeleton = model_->getSkeleton();
    if (skeleton == nullptr){
        LOG_WARNING("The model '" + name_ + "' has no skeleton to attach '" + file + "' to.");
        return false;
    }
    // Bones are called bone0, bone1... and the skeleton also has a root bone.
    const int bone_number = (bone >= 0) ? bone : static_cast<int>(skeleton->getNumBones()) - 2;
    const Ogre::String bone_name = "bone" + std::to_string(bone_number);
    if (!skeleton->hasBone(bone_name)){
        LOG_WARNING("The model '" + name_ + "' has no bone '" + bone_name + "'.");
        return false;
    }
    if (!Ogre::ResourceGroupManager::getSingleton().resourceExists(resource_group_, file)){
        LOG_WARNING("The model '" + file + "' to attach to '" + name_ + "' doesn't exist.");
        return false;
    }
    attached_model_ = scene_manager->createEntity(name_ + "/" + bone_name + "/" + file, file, resource_group_);
    ShadeVertexColours(attached_model_);
    // The vertices of an exported model already include the orientation of the root of its skeleton, the
    // same one the bone of this skeleton has. Undo it, or it would be applied twice.
    Ogre::Quaternion offset = Ogre::Quaternion::IDENTITY;
    Ogre::SkeletonInstance* attached_skeleton = attached_model_->getSkeleton();
    if (attached_skeleton != nullptr && attached_skeleton->hasBone("root")){
        offset = attached_skeleton->getBone("root")->getOrientation().Inverse();
    }
    // Extra rotation around the axes of the model itself (the ones of the original files).
    const Ogre::Quaternion extra
      = Ogre::Quaternion(Ogre::Degree(rx), Ogre::Vector3::UNIT_X)
      * Ogre::Quaternion(Ogre::Degree(ry), Ogre::Vector3::UNIT_Y)
      * Ogre::Quaternion(Ogre::Degree(rz), Ogre::Vector3::UNIT_Z);
    offset = extra * offset;
    model_->attachObjectToBone(bone_name, attached_model_, offset);
    attached_model_->setVisible(model_->isVisible());
    return true;
}

void EntityModel::ScriptSetBlend(const int blend){
    if (blend == blend_) return;
    blend_ = blend;
    // The model held in a bone (a weapon) is drawn like the body.
    std::vector<Ogre::Entity*> entities {model_};
    if (attached_model_ != nullptr) entities.push_back(attached_model_);
    for (Ogre::Entity* entity : entities)
    for (unsigned int s = 0; s < entity->getNumSubEntities(); ++ s){
        Ogre::SubEntity* sub_entity = entity->getSubEntity(s);
        // Materials are shared among all the entities of a mesh, so use one of its own.
        Ogre::MaterialPtr material = OwnMaterial(sub_entity);
        for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
            Ogre::Technique* technique = material->getTechnique(t);
            for (unsigned short p = 0; p < technique->getNumPasses(); ++ p){
                Ogre::Pass* pass = technique->getPass(p);
                switch (blend){
                    case BLEND_ADDITIVE:
                        pass->setSceneBlending(Ogre::SBT_ADD);
                        pass->setDepthWriteEnabled(false);
                        pass->setLightingEnabled(false);
                        break;
                    case BLEND_ALPHA:
                        pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
                        pass->setDepthWriteEnabled(false);
                        pass->setLightingEnabled(false);
                        break;
                    default:
                        pass->setSceneBlending(Ogre::SBT_REPLACE);
                        pass->setDepthWriteEnabled(true);
                }
            }
        }
        RefreshShaders(material);
    }
}

/**
 * Gets a texture of one white pixel, for the parts that have no texture (they only have the colours of
 * the vertices), so a texture unit can give them an opacity.
 */
static Ogre::TexturePtr GetWhiteTexture(){
    const Ogre::String name = "vgears_white_1x1";
    Ogre::TextureManager& manager = Ogre::TextureManager::getSingleton();
    Ogre::TexturePtr texture = manager.getByName(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    if (texture != nullptr) return texture;
    texture = manager.createManual(
      name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, Ogre::TEX_TYPE_2D, 1, 1, 0, Ogre::PF_BYTE_RGBA
    );
    unsigned char pixel[4] = {255, 255, 255, 255};
    Ogre::PixelBox box(Ogre::Box(0, 0, 1, 1), Ogre::PF_BYTE_RGBA, pixel);
    texture->getBuffer()->blitFromMemory(box);
    return texture;
}

void EntityModel::ScriptSetAlpha(const float alpha){
    if (blend_ == BLEND_NORMAL) return;
    const float a = std::max(0.0f, std::min(1.0f, alpha));
    // In the additive blend the brightness is the opacity.
    ApplyColour(blend_ == BLEND_ADDITIVE ? Ogre::ColourValue(a, a, a) : Ogre::ColourValue(1.0f, 1.0f, 1.0f, a));
}

void EntityModel::ScriptSetTint(const float r, const float g, const float b){
    if (blend_ != BLEND_ADDITIVE) return;
    ApplyColour(Ogre::ColourValue(r, g, b));
}

void EntityModel::ApplyColour(const Ogre::ColourValue& colour){
    std::vector<Ogre::Entity*> entities {model_};
    if (attached_model_ != nullptr) entities.push_back(attached_model_);
    for (Ogre::Entity* entity : entities)
    for (unsigned int s = 0; s < entity->getNumSubEntities(); ++ s){
        Ogre::MaterialPtr material = entity->getSubEntity(s)->getMaterial();
        for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
            Ogre::Technique* technique = material->getTechnique(t);
            for (unsigned short p = 0; p < technique->getNumPasses(); ++ p){
                Ogre::Pass* pass = technique->getPass(p);
                // Parts with only vertex colours have no texture unit to change, so give them a white one.
                if (pass->getNumTextureUnitStates() == 0) pass->createTextureUnitState()->setTexture(GetWhiteTexture());
                for (unsigned short u = 0; u < pass->getNumTextureUnitStates(); ++ u){
                    Ogre::TextureUnitState* unit = pass->getTextureUnitState(u);
                    if (blend_ == BLEND_ADDITIVE){
                        // The colour is added, so less brightness is less opacity.
                        unit->setColourOperationEx(
                          Ogre::LBX_MODULATE, Ogre::LBS_TEXTURE, Ogre::LBS_MANUAL,
                          Ogre::ColourValue::White, colour
                        );
                    }
                    else{
                        unit->setAlphaOperation(
                          Ogre::LBX_MODULATE, Ogre::LBS_TEXTURE, Ogre::LBS_MANUAL, 1.0f, colour.a
                        );
                    }
                }
            }
        }
    }
}

void EntityModel::ReleaseResources(){
    // The materials are used by the model, so make it use none before removing them.
    for (const Ogre::String& name : own_materials_){
        // The group is not known here (the material has the one of the original), so search all.
        Ogre::MaterialManager& manager = Ogre::MaterialManager::getSingleton();
        Ogre::MaterialPtr material = manager.getByName(
          name, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME
        );
        if (material != nullptr) manager.remove(material);
    }
    own_materials_.clear();
    original_materials_.clear();
}

void EntityModel::ScriptTwistBones(const float x, const float y, const float z){
    Ogre::SkeletonInstance* skeleton = model_->getSkeleton();
    if (skeleton == nullptr) return;
    if (twisted_bones_.empty()){
        // Take the pose the animations give now, and stop them: the bones are set by hand from here.
        skeleton->setAnimationState(*model_->getAllAnimationStates());
        for (unsigned short i = 0; i < skeleton->getNumBones(); ++ i){
            Ogre::Bone* bone = skeleton->getBone(i);
            twisted_bones_.push_back(bone->getInitialOrientation().Inverse() * bone->getOrientation());
        }
        for (unsigned short i = 0; i < skeleton->getNumBones(); ++ i)
            skeleton->getBone(i)->setManuallyControlled(true);
        if (animation_current_ != nullptr) animation_current_->setEnabled(false);
    }
    for (unsigned short i = 0; i < skeleton->getNumBones(); ++ i){
        Ogre::Bone* bone = skeleton->getBone(i);
        Ogre::Matrix3 matrix;
        twisted_bones_[i].ToRotationMatrix(matrix);
        // The animations are loaded as Z(-y) * X(-x) * Y(-z) from their angles (see AFile).
        Ogre::Radian yaw, pitch, roll;
        matrix.ToEulerAnglesZXY(yaw, pitch, roll);
        matrix.FromEulerAnglesZXY(
          yaw - Ogre::Radian(Ogre::Degree(y)), pitch - Ogre::Radian(Ogre::Degree(x)),
          roll - Ogre::Radian(Ogre::Degree(z))
        );
        bone->setOrientation(bone->getInitialOrientation() * Ogre::Quaternion(matrix));
    }
}

void EntityModel::ScriptSetTransparent(const bool transparent){
    StopColourFade();
    // ff7.exe gives the colours of the model an alpha of 192 (0x64b4d2).
    const float alpha = transparent ? 192.0f / 255.0f : 1.0f;
    for (unsigned int s = 0; s < model_->getNumSubEntities(); ++ s){
        Ogre::MaterialPtr material = OwnMaterial(model_->getSubEntity(s));
        for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
            Ogre::Technique* technique = material->getTechnique(t);
            for (unsigned short p = 0; p < technique->getNumPasses(); ++ p){
                Ogre::Pass* pass = technique->getPass(p);
                pass->setSceneBlending(transparent ? Ogre::SBT_TRANSPARENT_ALPHA : Ogre::SBT_REPLACE);
                // The depth is written even if the model is transparent: the layers of the background are
                // drawn after the models and use the depth to stay in front of them, so a model that
                // doesn't write it is covered by the background and is not seen at all.
                pass->setDepthWriteEnabled(true);
                // Parts with only vertex colours need a texture unit to take the opacity.
                if (pass->getNumTextureUnitStates() == 0)
                    pass->createTextureUnitState()->setTexture(GetWhiteTexture());
                for (unsigned short u = 0; u < pass->getNumTextureUnitStates(); ++ u){
                    pass->getTextureUnitState(u)->setAlphaOperation(
                      Ogre::LBX_MODULATE, Ogre::LBS_TEXTURE, Ogre::LBS_MANUAL, 1.0f, alpha
                    );
                }
            }
        }
        RefreshShaders(material);
    }
}

void EntityModel::ScriptSetColourOffset(const int red, const int green, const int blue){
    StopColourFade();
    ApplyColourOffset(red, green, blue);
}

void EntityModel::ScriptSetColourFade(
  const int red, const int green, const int blue, const int end_red, const int end_green,
  const int end_blue, const int step_red, const int step_green, const int step_blue
){
    StopColourFade();
    fade_.Set(
      {red, green, blue}, {end_red, end_green, end_blue}, {step_red, step_green, step_blue}
    );
}

void EntityModel::ScriptStartColourFade(){
    if (fading_) return;
    fading_ = true;
    // The first frame is drawn at once.
    fade_time_ = 1.0f / 30.0f;
}

int EntityModel::ScriptKawaiSync(){
    if (!fading_) return 1;
    fade_sync_.push_back(ScriptManager::getSingleton().GetCurrentScriptId());
    return -1;
}

void EntityModel::UpdateColourFade(const float delta){
    if (!fading_) return;
    fade_time_ += delta;
    // The frames of the game are 30 in a second.
    const float frame = 1.0f / 30.0f;
    while (fading_ && fade_time_ >= frame){
        fade_time_ -= frame;
        int colour[3];
        const bool ended = fade_.Step(colour);
        ApplyColourOffset(colour[0], colour[1], colour[2]);
        if (ended) StopColourFade();
    }
}

void EntityModel::StopColourFade(){
    fading_ = false;
    for (const ScriptId& script : fade_sync_)
        ScriptManager::getSingleton().ContinueScriptExecution(script);
    fade_sync_.clear();
}

void EntityModel::ApplyColourOffset(const int red, const int green, const int blue){
    // ff7.exe leaves the model as it is with values out of range (0x64e9b0).
    if (std::abs(red) > 255 || std::abs(green) > 255 || std::abs(blue) > 255) return;
    colour_offset_ = Ogre::ColourValue(red / 255.0f, green / 255.0f, blue / 255.0f, 0.0f);
    ApplyEmission();
}

void EntityModel::ApplyEmission(){
    // The light that a surface gives out is added to its colour, also when it is negative.
    const Ogre::ColourValue offset(
      colour_offset_.r + shine_level_, colour_offset_.g + shine_level_,
      colour_offset_.b + shine_level_, 0.0f
    );
    for (unsigned int s = 0; s < model_->getNumSubEntities(); ++ s){
        Ogre::MaterialPtr material = OwnMaterial(model_->getSubEntity(s));
        for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
            Ogre::Technique* technique = material->getTechnique(t);
            for (unsigned short p = 0; p < technique->getNumPasses(); ++ p)
                technique->getPass(p)->setSelfIllumination(offset);
        }
    }
}

void EntityModel::FindParts(){
    if (parts_searched_) return;
    parts_searched_ = true;
    // The sub meshes by number, with their names.
    std::map<unsigned int, Ogre::String> names;
    for (const auto& part : model_->getMesh()->getSubMeshNameMap()) names[part.second] = part.first;
    std::map<Ogre::String, unsigned int> by_name;
    for (const auto& sub_mesh : names){
        // The first two names of bone/file/group make a part.
        const size_t first = sub_mesh.second.find('/');
        const size_t second = (first == Ogre::String::npos)
          ? Ogre::String::npos : sub_mesh.second.find('/', first + 1);
        const Ogre::String key = sub_mesh.second.substr(0, second);
        auto found = by_name.find(key);
        if (found == by_name.end()){
            found = by_name.emplace(key, static_cast<unsigned int>(parts_.size())).first;
            parts_.emplace_back();
        }
        parts_[found->second].push_back(sub_mesh.first);
    }
}

void EntityModel::ScriptSetPartVisible(const int part, const bool visible){
    FindParts();
    if (part < 0 || part >= static_cast<int>(parts_.size())){
        LOG_WARNING("The model '" + name_ + "' has no part " + std::to_string(part) + ".");
        return;
    }
    for (const unsigned int sub_entity : parts_[part]) model_->getSubEntity(sub_entity)->setVisible(visible);
}

void EntityModel::ScriptShowAllParts(){
    for (unsigned int s = 0; s < model_->getNumSubEntities(); ++ s)
        model_->getSubEntity(s)->setVisible(true);
}

void EntityModel::ScriptSetShine(const bool shine){
    if (shine == shine_) return;
    shine_ = shine;
    shine_time_ = 0.0f;
    if (!shine_ && shine_level_ != 0.0f){
        shine_level_ = 0.0f;
        ApplyEmission();
    }
}

void EntityModel::UpdateShine(const float delta){
    if (!shine_) return;
    shine_time_ += delta;
    const float level = Glint::Level(shine_time_);
    // The change is only drawn when it can be seen.
    if (std::fabs(level - shine_level_) < 1.0f / 255.0f && !(level == 0.0f && shine_level_ != 0.0f))
        return;
    shine_level_ = level;
    ApplyEmission();
}

/// The bias of the depth of the parts of the face that have a texture, see {@see EntityModel::FindEyes}.
static const float FACE_DEPTH_BIAS = 2.0f;

void EntityModel::FindEyes(){
    if (eyes_searched_) return;
    eyes_searched_ = true;
    Ogre::String model_name;
    Ogre::String extension;
    Ogre::StringUtil::splitBaseFilename(model_->getMesh()->getName(), model_name, extension);
    Ogre::ResourceGroupManager& resources = Ogre::ResourceGroupManager::getSingleton();
    // The parts of the head, in their order. They are called head/<file>/<number>.
    std::map<int, unsigned int> head;
    for (const auto& part : model_->getMesh()->getSubMeshNameMap()){
        if (!Ogre::StringUtil::startsWith(part.first, "head/", false)) continue;
        const size_t number = part.first.find_last_of('/');
        head[Ogre::StringConverter::parseInt(part.first.substr(number + 1))] = part.second;
    }
    // The models of the battles have no parts of the head with that name: the parts are called
    // <bone>/<piece>/<number>, and the face is the pieces that have a texture over a part 0 with none. They
    // are on the same surface as the skin and need the same bias, or the eyes are hidden by it.
    if (head.empty()){
        const auto& parts = model_->getMesh()->getSubMeshNameMap();
        for (const auto& face : parts){
            const size_t number = face.first.find_last_of('/');
            if (number == Ogre::String::npos || Ogre::StringConverter::parseInt(face.first.substr(number + 1), 0) < 1)
                continue;
            if (parts.find(face.first.substr(0, number) + "/0") == parts.end()) continue;
            const Ogre::MaterialPtr material = model_->getSubEntity(face.second)->getMaterial();
            if (
              material->getNumTechniques() == 0 || material->getTechnique(0)->getNumPasses() == 0
              || material->getTechnique(0)->getPass(0)->getNumTextureUnitStates() == 0
            ) continue;
            for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
                Ogre::Technique* technique = material->getTechnique(t);
                for (unsigned short p = 0; p < technique->getNumPasses(); ++ p)
                    technique->getPass(p)->setDepthBias(FACE_DEPTH_BIAS, FACE_DEPTH_BIAS);
            }
        }
        return;
    }
    // As ff7.exe does (0x649620), the left eye is the first part of the head with a texture,
    // and the right one is the next part.
    auto part = head.begin();
    for (; part != head.end(); ++ part){
        const Ogre::MaterialPtr material = model_->getSubEntity(part->second)->getMaterial();
        if (
          material->getNumTechniques() > 0 && material->getTechnique(0)->getNumPasses() > 0
          && material->getTechnique(0)->getPass(0)->getNumTextureUnitStates() > 0
        ) break;
    }
    // The eyes and the mouth are drawn over the skin of the face, on the same surface. Which one is drawn last
    // depends on the order the renderer gives to the materials, and a material that was copied (to change the eye
    // texture) is not given the same order as the original, so the face can cover the eyes. A bias in the depth
    // brings these parts forward, whatever the order is.
    for (auto face = part; face != head.end(); ++ face){
        const Ogre::MaterialPtr material = model_->getSubEntity(face->second)->getMaterial();
        for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
            Ogre::Technique* technique = material->getTechnique(t);
            for (unsigned short p = 0; p < technique->getNumPasses(); ++ p)
                technique->getPass(p)->setDepthBias(FACE_DEPTH_BIAS, FACE_DEPTH_BIAS);
        }
    }
    const char* suffixes[] = {"_eye_left.png", "_eye_right.png"};
    for (unsigned int side = 0; side < 2 && part != head.end(); ++ side, ++ part){
        const Ogre::String texture = model_name + suffixes[side];
        if (!resources.resourceExists(resource_group_, texture)) continue;
        const Ogre::MaterialPtr material = model_->getSubEntity(part->second)->getMaterial();
        if (material->getTechnique(0)->getPass(0)->getNumTextureUnitStates() == 0) continue;
        eyes_[side].sub_entity = part->second;
        eyes_[side].closed = texture;
        eyes_[side].open
          = material->getTechnique(0)->getPass(0)->getTextureUnitState(0)->getTextureName();
    }
}

void EntityModel::DrawEye(const unsigned int side, const bool closed){
    const Eye& eye = eyes_[side];
    if (eye.closed.empty()) return;
    Ogre::MaterialPtr material = OwnMaterial(model_->getSubEntity(eye.sub_entity));
    for (unsigned short t = 0; t < material->getNumTechniques(); ++ t){
        Ogre::Technique* technique = material->getTechnique(t);
        for (unsigned short p = 0; p < technique->getNumPasses(); ++ p){
            Ogre::Pass* pass = technique->getPass(p);
            if (pass->getNumTextureUnitStates() == 0) continue;
            Ogre::TextureUnitState* unit = pass->getTextureUnitState(0);
            const Ogre::String& texture = closed ? eye.closed : eye.open;
            if (unit->getTextureName() != texture) unit->setTextureName(texture);
        }
    }
}

void EntityModel::ScriptSetEyes(const int left, const int right, const int third){
    StopColourFade();
    FindEyes();
    blinking_ = (left == 1 && right == 1 && third == 0);
    if (left < 1 || left > 2 || right < 1 || right > 2) return;
    DrawEye(0, left == 2);
    DrawEye(1, right == 2);
}

void EntityModel::ScriptSetBlinking(const bool blink){blinking_ = blink;}

void EntityModel::UpdateBlinking(const float delta){
    if (!blinking_) return;
    FindEyes();
    if (eyes_[0].closed.empty() && eyes_[1].closed.empty()) return;
    // ff7.exe (0x6399ac): the eyes are closed for one frame every 64 to 95 frames.
    blink_time_ += delta;
    const float frame = 1.0f / 30.0f;
    if (blink_time_ < frame) return;
    // At most one step in each update, or a long frame could skip the closed eyes.
    blink_time_ = std::min(blink_time_ - frame, frame);
    const bool closed = (blink_frames_ == 0);
    if (closed) blink_frames_ = 64 + std::rand() % 32;
    else -- blink_frames_;
    DrawEye(0, closed);
    DrawEye(1, closed);
}

void EntityModel::ScriptResetLook(){
    for (auto& original : original_materials_) original.first->setMaterial(original.second);
    ReleaseResources();
    blend_ = Entity::BLEND_NORMAL;
    if (twisted_bones_.empty()) return;
    Ogre::SkeletonInstance* skeleton = model_->getSkeleton();
    for (unsigned short i = 0; i < skeleton->getNumBones(); ++ i){
        Ogre::Bone* bone = skeleton->getBone(i);
        bone->setManuallyControlled(false);
        bone->reset();
    }
    twisted_bones_.clear();
    if (animation_current_ != nullptr) animation_current_->setEnabled(true);
}

void EntityModel::PlayAnimation(
  const Ogre::String& animation, Entity::AnimationState state,
  Entity::AnimationPlayType play_type, const float start, const float end
){
    // Twisted bones don't follow any animation.
    if (!twisted_bones_.empty()) return;
    if (animation_current_ != nullptr) animation_current_->setEnabled(false);
    if (
      model_->getAllAnimationStates() != nullptr
      && model_->getAllAnimationStates()->hasAnimationState(animation) == true
    ){
        animation_current_name_ = animation;
        animation_current_ = model_->getAnimationState(animation);
        animation_current_->setLoop((play_type == Entity::PLAY_LOOPED) ? true : false);
        // Single frame animations have no length. A looping animation without length wraps its
        // time position dividing by zero, ends up with a time that is not a number, and never
        // finishes, so any script waiting for it would wait forever.
        if (animation_current_->getLength() <= 0.0f) animation_current_->setLoop(false);
        animation_current_->setEnabled(true);
        // A pose at the very end of the animation (the dead soldiers of shpin_3, that hold the last
        // frame) is shown as the first frame: past the last key, the interpolation goes on to the
        // first one, as it does when it loops. The time stays a hair before the end.
        float time = (start == -1) ? animation_current_->getLength() : start;
        const float length = animation_current_->getLength();
        if (length > 0.0f && time >= length) time = std::max(0.0f, length - 0.0005f);
        animation_current_->setTimePosition(time);
        animation_end_time_ = (end == -1) ? animation_current_->getLength() : end;
        animation_hold_ = (start != -1 && start == end) ? 1.0f / 30.0f : 0.0f;
        animation_state_ = state;
        animation_play_type_ = play_type;
    }
    else{
        // Idle is hard coded to the default animation,
        // so don't spam crazy amounts of errors if its not found.
        if (animation != "Idle"){
            LOG_ERROR(
              "Animation '" + animation + "' doesn't exist in model '" + model_->getName() + "'."
            );
        }
    }
}

void EntityModel::PlayAnimationContinue(const Ogre::String& animation){
    if (
      // If animation isn't being played...
      animation_current_ == nullptr
      // ... the animatio to play exists (use this to avoid exception)...
      || (model_->getAllAnimationStates()->hasAnimationState(animation) == true
      && (
        // and (the requested animation is not currently playing...
        animation_current_ != model_->getAnimationState(animation)
        // or it's currently playing  but it's not looped)
        || animation_play_type_ != Entity::PLAY_LOOPED))
    ){
        PlayAnimation(animation, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, 0, -1);
    }
}

void EntityModel::StopAnimation(){
    if (animation_current_ != nullptr){
        animation_current_->setEnabled(false);
        animation_current_ = nullptr;
    }
    animation_current_name_.clear();
}

void EntityModel::PlayAnimationPaused(const Ogre::String& animation){
    if (!HasAnimation(animation)) return;
    if (animation_frozen_ && animation_current_name_ == animation) return;
    PlayAnimation(animation, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, 0, -1);
    animation_speed_ = 0.0f;
    animation_frozen_ = true;
}

void EntityModel::UnfreezeAnimation(){
    if (!animation_frozen_) return;
    animation_speed_ = 1.0f;
    animation_frozen_ = false;
}

bool EntityModel::HasAnimation(const Ogre::String& animation) const{
    return model_->getAllAnimationStates() != nullptr
      && model_->getAllAnimationStates()->hasAnimationState(animation);
}

void EntityModel::UpdateAnimation(const float delta){
    if (animation_current_ != nullptr && twisted_bones_.empty()){
        if (animation_hold_ > 0.0f){
            animation_hold_ -= delta;
            if (animation_hold_ > 0.0f) return;
        }
        float delta_mod = delta * animation_speed_;
        bool stop_check
          = (animation_current_->hasEnded() == true)
          || (animation_current_->getTimePosition() + delta_mod >= animation_end_time_);

        if (stop_check == true){
            //LOG_TRIVIAL("Animation finished for entity \"" + name_ + "\".");
            for (size_t i = 0; i < animation_sync_.size(); ++ i)
                ScriptManager::getSingleton().ContinueScriptExecution(animation_sync_[i]);
            animation_sync_.clear();

            // The models that go over a movie with the camera of the movie (the characters that fall
            // with the bridge) keep the last pose of their animation while it plays, and don't go
            // back to standing at their positions in the middle of the shot.
            MoviePlayer* movie = EntityManager::getSingleton().GetMoviePlayer();
            if (
              animation_play_type_ == Entity::PLAY_DEFAULT && movie != nullptr
              && movie->IsDrawnBehind() == true
            ){
                animation_current_->setTimePosition(animation_end_time_);
            }
            else if (animation_play_type_ == Entity::PLAY_DEFAULT){
                float time = (animation_current_->hasEnded() != true)
                  ? animation_current_->getTimePosition() : 0;
                PlayAnimation(
                  animation_default_, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, time, -1
                );
                animation_current_->addTime(delta_mod);
            }
            else if (animation_play_type_ == Entity::PLAY_LOOPED){
                float time = (animation_current_->hasEnded() != true)
                  ? animation_current_->getTimePosition()
                  : animation_current_->getTimePosition() - animation_current_->getLength();
                PlayAnimation(
                  animation_current_name_, Entity::AUTO_ANIMATION, Entity::PLAY_LOOPED, time, -1
                );
                animation_current_->addTime(delta_mod);
            }
        }
        else animation_current_->addTime(delta_mod);
    }
}
