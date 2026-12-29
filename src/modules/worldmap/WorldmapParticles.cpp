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

#include "modules/worldmap/WorldmapParticles.h"
#include "modules/worldmap/WorldmapBend.h"
#include "modules/worldmap/WorldmapTerrain.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <tinyxml.h>
#include <OgreCamera.h>
#include <OgreException.h>
#include <OgreLogManager.h>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>
#include "engine/entity/EntityManager.h"
#include "engine/entity/EntityModel.h"
#include "modules/worldmap/WorldmapTextures.h"

namespace VGears {

    using namespace Ogre;

    /// Units of the game in a unit of the world.
    static const float UNIT = 4096.0f;
    /// Frames of the game in a second.
    static const float FRAME_SECONDS = 1.0f / 30.0f;
    static const size_t MAX_PARTICLES = 256;
    /// Positions that the wake keeps (48 in ff7.exe), its quads and the half size of each one. They are
    /// drawn with eight images of the texture of the Zolom (midg.tim in ff7.exe, 0x750a06): each quad uses the
    /// palette that has the number of its image, and in that file all of them are the same.
    static const size_t WAKE_LENGTH = 48;
    static const int WAKE_QUADS = 12;
    static const float WAKE_HALF_SIZE = 300.0f / UNIT;
    static const int WAKE_IMAGES = 8;

    /// Turns a vector around the vertical axis: 0 faces +Z.
    static Vector3 Turn(const Vector3& vector, const float angle){
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        return Vector3(vector.x * c + vector.z * s, vector.y, vector.z * c - vector.x * s);
    }

    void WorldmapParticles::Load(){
        frames_.clear();
        types_.clear();
        TiXmlDocument document("./game/world/particles.xml");
        if (!document.LoadFile() || document.RootElement() == nullptr){
            LogManager::getSingleton().logMessage("The particles of the world map were not found.");
            return;
        }
        TiXmlElement* root = document.RootElement();
        for (TiXmlElement* e = root->FirstChildElement("type"); e != nullptr; e = e->NextSiblingElement("type")){
            Type type = {0, false};
            int flat = 0;
            e->QueryIntAttribute("frame", &type.frame);
            e->QueryIntAttribute("flat", &flat);
            type.flat = flat != 0;
            types_.push_back(type);
        }
        for (TiXmlElement* e = root->FirstChildElement("frame"); e != nullptr; e = e->NextSiblingElement("frame")){
            Frame f = {};
            std::istringstream values(e->Attribute("values") ? e->Attribute("values") : "");
            values >> f.duration >> f.mode >> f.width >> f.height >> f.u0 >> f.v0 >> f.u1 >> f.v1 >> f.palette;
            frames_.push_back(f);
        }
    }

    void WorldmapParticles::Clear(){
        particles_.clear();
        for (Trail& trail : trails_) trail = Trail();
        wake_.clear();
        Hide();
    }

    void WorldmapParticles::Emit(
      const int type, const Vector3& position, const float heading, const Vector3& offset,
      const float velocity_heading, const Vector3& velocity, const float gravity, const int size
    ){
        if (type < 0 || type >= static_cast<int>(types_.size()) || particles_.size() >= MAX_PARTICLES) return;
        const int frame = types_[type].frame;
        if (frame < 0 || frame >= static_cast<int>(frames_.size())) return;
        Particle p;
        p.position = position + Turn(offset, heading) / UNIT;
        p.velocity = Turn(velocity, velocity_heading) / UNIT;
        // The flat ones lie the other way around from the entity.
        p.heading = heading + Math::PI;
        p.gravity = gravity / UNIT;
        p.flat = types_[type].flat;
        p.frame = frame;
        p.timer = frames_[frame].duration & 0x7f;
        p.brightness = (frames_[frame].mode & 0x1c) == 8 ? 0 : 128;
        p.width = size > 0 ? size : frames_[frame].width;
        p.height = size > 0 ? size : frames_[frame].height;
        p.fading = false;
        particles_.push_back(p);
    }

    void WorldmapParticles::Spawn(
      const int effect, const Vector3& at, const float heading, const bool flying, const bool from_front
    ){
        const Vector3 none = Vector3::ZERO;
        switch (effect){
            case 1:{
                // A ring of eight splashes that move away.
                struct Splash{int type; float x, z, vx, vz;};
                const Splash splashes[] = {
                    {28, 0, 500, 0, 30}, {32, 0, -500, 0, -30}, {35, 353, 353, 21, 21}, {29, -353, 353, -21, 21},
                    {31, -353, -353, -21, -21}, {33, 353, -353, 21, -21}, {34, 500, 0, 30, 0}, {30, -500, 0, -30, 0}
                };
                for (const Splash& s : splashes){
                    Emit(s.type, at, 0, Vector3(s.x, 0, s.z), 0, Vector3(s.vx, 0, s.vz), 0, 0);
                }
                break;
            }
            case 2:{
                // Something that jumps out in any direction and falls.
                const float angle = Math::RangeRandom(0.0f, Math::TWO_PI);
                Emit(49, at, angle, Vector3(0, 0, 500), 0, Vector3(std::sin(angle) * 64.0f, 120, 0), 20, 0);
                break;
            }
            case 3:
                Emit(
                  56, at, heading, Vector3(0, 300, -1000),
                  heading + Math::RangeRandom(-1024.0f, 1016.0f) * Math::TWO_PI / UNIT, Vector3(0, 20, -10), 1, 0
                );
                break;
            case 4:
            case 5:
                // ff7.exe places it from the position of the entity.
                Emit(
                  effect == 4 ? 57 : 58, at, heading, from_front ? none : Vector3(30, 400, 500), 0, none, 0, 11
                );
                break;
            case 6:
                Emit(7, at, 0, none, 0, Vector3(0, 50, 0), 0, 16);
                break;
            case 20:
            case 21:
            case 22:
            case 23:
                Emit(
                  effect, at, heading, Vector3(0, flying ? 300 : 600, -200), 0,
                  Vector3(0, effect == 23 ? 50 : 0, 0), 0, 0
                );
                break;
            default:
                break;
        }
    }

    void WorldmapParticles::StartTrail(
      const int slot, const std::string& entity, const int effect, const int interval
    ){
        if (slot < 0 || slot > 1) return;
        trails_[slot].entity = entity;
        trails_[slot].effect = effect;
        trails_[slot].interval = std::max(interval, 1);
        trails_[slot].counter = 0;
    }

    void WorldmapParticles::StopTrail(const int slot){
        if (slot >= 0 && slot <= 1) trails_[slot] = Trail();
    }

    void WorldmapParticles::AddWake(const Vector3& position, const float heading){
        wake_.push_front({position, heading});
        if (wake_.size() > WAKE_LENGTH) wake_.pop_back();
    }

    void WorldmapParticles::ClearWake(){wake_.clear();}

    void WorldmapParticles::Wrap(const WorldmapTerrain& terrain, const Vector3& focus){
        for (Particle& particle : particles_) particle.position = terrain.NearestCopy(particle.position, focus);
        for (auto& wake : wake_) wake.position = terrain.NearestCopy(wake.position, focus);
    }

    void WorldmapParticles::Step(){
        for (Trail& trail : trails_){
            if (trail.interval <= 0 || -- trail.counter > 0) continue;
            EntityModel* entity
              = dynamic_cast<EntityModel*>(EntityManager::getSingleton().GetEntity(trail.entity));
            if (entity == nullptr || !entity->IsVisible()){
                trail = Trail();
                continue;
            }
            trail.counter = trail.interval;
            const Radian heading
              = entity->GetModel()->getParentSceneNode()->getParentSceneNode()->getOrientation().getYaw();
            Spawn(trail.effect, entity->GetPosition(), heading.valueRadians(), false);
        }
        std::vector<Particle> alive;
        alive.reserve(particles_.size());
        for (Particle p : particles_){
            p.position += p.velocity;
            p.velocity.y -= p.gravity;
            const Frame& frame = frames_[p.frame];
            if (frame.mode == 2) p.brightness -= 1;
            else switch (frame.mode & 0x1c){
                case 4:
                    // It fades while it grows.
                    p.brightness -= 12;
                    p.width = std::min(p.width + 16, 255);
                    p.height = std::min(p.height + 16, 255);
                    break;
                case 8:
                    p.brightness += p.fading ? -8 : 8;
                    if (p.brightness >= 128) p.fading = true;
                    break;
                case 16:
                    p.brightness -= 16;
                    break;
                case 20:
                    p.brightness -= 8;
                    break;
                case 24:
                    // It grows and shrinks up to a size.
                    if (p.width < 32) p.width = p.height = std::max(0, p.width + ((p.width & 0xf) != 0 ? 3 : -5));
                    break;
                default:
                    break;
            }
            p.brightness = std::max(0, std::min(p.brightness, 128));
            if (-- p.timer <= 0){
                int next = p.frame + 1;
                if (next >= static_cast<int>(frames_.size())) continue;
                if ((frames_[next].duration & 0x80) != 0){
                    // The end of the sequence: back to its start, or gone.
                    if ((frame.mode & 0x1c) != 0x18) continue;
                    next = p.frame;
                    while (next > 0 && (frames_[next].duration & 0x80) == 0) -- next;
                }
                p.frame = next;
                p.timer = frames_[next].duration & 0x7f;
            }
            alive.push_back(p);
        }
        particles_.swap(alive);
    }

    void WorldmapParticles::Update(const float delta_time, const Camera* camera){
        if (frames_.empty()) return;
        time_ = std::min(time_ + delta_time, 0.25f);
        while (time_ >= FRAME_SECONDS){
            time_ -= FRAME_SECONDS;
            Step();
        }
        Draw(camera);
    }

    /// Material of a palette of the effect sheet.
    static std::string SheetMaterial(const int palette, const bool additive){
        const std::string name = "WorldMapFx_" + std::to_string(palette) + (additive ? "_add" : "_alpha");
        if (!MaterialManager::getSingleton().getByName(name).isNull()) return name;
        const std::string texture = LoadPaletteWorldMapTexture("dfx", palette);
        MaterialPtr material
          = MaterialManager::getSingleton().create(name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Pass* pass = material->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        pass->setFog(true);
        pass->setDepthWriteEnabled(false);
        pass->setCullingMode(CULL_NONE);
        pass->setSceneBlending(additive ? SBT_ADD : SBT_TRANSPARENT_ALPHA);
        pass->createTextureUnitState(texture)->setTextureFiltering(TFO_NONE);
        return name;
    }

    /// Material of the wake of the Zolom: the texture of the Zolom, with the transparent colour left out.
    static std::string WakeMaterial(){
        const std::string name = "WorldMapWake";
        if (!MaterialManager::getSingleton().getByName(name).isNull()) return name;
        const std::string texture = LoadPaletteWorldMapTexture("midg", 0, 0.5f);
        MaterialPtr material
          = MaterialManager::getSingleton().create(name, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        Pass* pass = material->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        pass->setFog(true);
        pass->setDepthWriteEnabled(false);
        pass->setCullingMode(CULL_NONE);
        pass->setSceneBlending(SBT_TRANSPARENT_ALPHA);
        pass->createTextureUnitState(texture)->setTextureFiltering(TFO_NONE);
        return name;
    }

    /// Adds a quad of the sheet: the corners go from the one of (u0, v0) around.
    static void AddQuad(
      ManualObject* object, const std::string& material, const Vector3 (&corners)[4],
      const float u0, const float v0, const float u1, const float v1, const ColourValue& colour
    ){
        object->begin(material, RenderOperation::OT_TRIANGLE_LIST);
        const Vector2 coords[4] = {Vector2(u0, v0), Vector2(u1, v0), Vector2(u1, v1), Vector2(u0, v1)};
        for (int i = 0; i < 4; ++ i){
            object->position(corners[i]);
            object->textureCoord(coords[i]);
            object->colour(colour);
        }
        object->quad(0, 1, 2, 3);
        object->end();
    }

    void WorldmapParticles::SetBend(const float start, const float pixels_per_unit){
        bend_start_ = start;
        bend_pixels_ = pixels_per_unit;
    }

    void WorldmapParticles::Draw(const Camera* camera){
        if (camera == nullptr) return;
        // The ground goes down further away, and what is on it goes with it.
        const Matrix4& view = camera->getViewMatrix();
        const auto lower = [this, &view](Vector3 (&corners)[4]){
            for (Vector3& corner : corners){
                const Vector3 seen = view * corner;
                if (-seen.z > 0.0f) corner.y -= WorldmapBend::Drop(-seen.z, seen.x, bend_start_, bend_pixels_);
            }
        };
        if (particles_.empty() && wake_.size() < WAKE_LENGTH / 4){
            Hide();
            return;
        }
        try{
            if (object_ == nullptr){
                SceneManager* scene = Root::getSingleton().getSceneManager("Scene");
                object_ = scene->createManualObject("WorldMapParticles");
                object_->setDynamic(true);
                AxisAlignedBox infinite;
                infinite.setInfinite();
                object_->setBoundingBox(infinite);
                scene->getRootSceneNode()->createChildSceneNode("WorldMapParticlesNode")->attachObject(object_);
            }
            object_->clear();
            // The wake: a quad every four positions, from the oldest one to the newest, with the images 7 to 4, 3 and
            // 3 to 0 of the texture of the Zolom (0x74c14d). The colour of each one is 0x80808080 (0x74c17b): half of
            // the texture, and half transparent, so it is a shadow over the swamp (the texture has it done).
            for (int quad = 0; quad < WAKE_QUADS; ++ quad){
                const int age = static_cast<int>(WAKE_LENGTH) - 4 - quad * 4;
                if (age >= static_cast<int>(wake_.size())) continue;
                const int image = quad < 4 ? 7 - quad : (quad >= 8 ? 11 - quad : 3);
                const Wake& wake = wake_[age];
                const Vector3 forward = Turn(Vector3(0, 0, WAKE_HALF_SIZE), wake.heading);
                const Vector3 right = Turn(Vector3(WAKE_HALF_SIZE, 0, 0), wake.heading);
                const Vector3 centre = wake.position + Vector3(0, 0.005f, 0);
                Vector3 corners[4] = {
                    centre - forward - right, centre - forward + right, centre + forward + right,
                    centre + forward - right
                };
                lower(corners);
                AddQuad(
                  object_, WakeMaterial(), corners, image * 16 / (16.0f * WAKE_IMAGES), 0.0f,
                  (image * 16 + 16) / (16.0f * WAKE_IMAGES), 1.0f, ColourValue(1, 1, 1, 1)
                );
            }
            const Vector3 camera_right = camera->getDerivedRight();
            const Vector3 camera_up = camera->getDerivedUp();
            for (const Particle& p : particles_){
                if (p.brightness <= 0) continue;
                const Frame& frame = frames_[p.frame];
                const float w = p.width * 8.0f / UNIT;
                const float h = p.height * 8.0f / UNIT;
                Vector3 across = camera_right * w;
                Vector3 down = -camera_up * h;
                if (p.flat){
                    across = Turn(Vector3(w, 0, 0), p.heading);
                    down = Turn(Vector3(0, 0, h), p.heading);
                }
                Vector3 corners[4] = {
                    p.position - across - down, p.position + across - down, p.position + across + down,
                    p.position - across + down
                };
                lower(corners);
                // The sheet is added to the picture: the brightness is how much of it.
                const float light = p.brightness / 128.0f;
                AddQuad(
                  object_, SheetMaterial(frame.palette, true), corners, frame.u0 / 256.0f, frame.v0 / 256.0f,
                  (frame.u1 + 1) / 256.0f, (frame.v1 + 1) / 256.0f, ColourValue(light, light, light, 1)
                );
            }
            object_->setVisible(true);
        }
        catch (const Ogre::Exception& exception){
            LogManager::getSingleton().logMessage("Can't draw the particles: " + exception.getDescription());
            Clear();
            frames_.clear();
        }
    }

    void WorldmapParticles::Hide(){
        if (object_ != nullptr) object_->setVisible(false);
    }
} // namespace VGears
