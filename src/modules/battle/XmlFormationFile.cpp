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

#include "modules/battle/XmlFormationFile.h"
#include "modules/battle/BattleManager.h"
#include "common/Logger.h"

XmlFormationFile::XmlFormationFile(const Ogre::String& file): XmlFile(file){}

XmlFormationFile::~XmlFormationFile(){}

void XmlFormationFile::LoadFormation(){
    TiXmlNode* node = file_.RootElement();
    if (node == nullptr || node->ValueStr() != "formation"){
        LOG_ERROR(file_.ValueStr() + " is not a valid fields map file! No <formation> in root.");
        return;
    }
    BattleManager::getSingleton().SetFormationId(GetInt(node, "id"));
    BattleManager::getSingleton().SetNextFormationId(GetInt(node, "next"));
    BattleManager::getSingleton().SetLayout(
      static_cast<BattleManager::LAYOUT>(GetInt(node, "layout"))
    );
    BattleManager::getSingleton().SetPreemptiveDisabled(GetInt(node, "preemptive_disabled") == 1);
    if (GetInt(node, "escapable") == 1)
        BattleManager::getSingleton().SetEscapeability(GetFloat(node, "escape_difficulty"));
    else BattleManager::getSingleton().SetEscapeability(-1.0f);
    BattleManager::getSingleton().SetSkipVictoryPose(GetInt(node, "skip_victory_pose") == 1);
    BattleManager::getSingleton().SetSkipSpoils(GetInt(node, "skip_spoils") == 1);
    node = node->FirstChild();
    while (node != nullptr){
        // Location data.
        if (node->Type() == TiXmlNode::TINYXML_ELEMENT && node->ValueStr() == "location"){
            int id = GetInt(node, "id");
            Ogre::String name(GetString(node, "name"));
            BattleManager::getSingleton().SetLocation(id, name);
        }
        else if (node->Type() == TiXmlNode::TINYXML_ELEMENT && node->ValueStr() == "arena"){
            bool is_arena = GetInt(node, "is_arena") == 1;
            BattleManager::getSingleton().SetArenaBattle(is_arena);
            if (is_arena){
                // The formations that can follow this one. The unused slots hold 0xFFFF, or 0 in the formations
                // that are arena battles but never start a chain.
                TiXmlNode* candidate = node->FirstChild();
                while (candidate != nullptr){
                    if (candidate->Type() == TiXmlNode::TINYXML_ELEMENT && candidate->ValueStr() == "next_candidate"){
                        int id = GetInt(candidate, "id", 0);
                        if (id > 0 && id != 0xFFFF) BattleManager::getSingleton().AddArenaCandidate(id);
                    }
                    candidate = candidate->NextSibling();
                }
            }
        }
        else if (node->Type() == TiXmlNode::TINYXML_ELEMENT && node->ValueStr() == "camera"){
            BattleManager::getSingleton().SetInitialCamera(GetInt(node, "initial"));
            BattleManager::getSingleton().SetIntroCamera(GetInt(node, "intro", -1));
            TiXmlNode* camera_node = node->FirstChild();
            while (camera_node != nullptr){
                int id = GetInt(camera_node, "id");
                Ogre::Vector3 pos = Ogre::Vector3(
                  GetFloat(camera_node, "x"), GetFloat(camera_node, "y"), GetFloat(camera_node, "z")
                );
                Ogre::Vector3 dir = Ogre::Vector3(
                  GetFloat(camera_node, "direction_x"), GetFloat(camera_node, "direction_y"),
                  GetFloat(camera_node, "direction_z")
                );
                BattleManager::getSingleton().AddCamera(id, pos, dir);
                camera_node = camera_node->NextSibling();
            }
        }
        else if (node->Type() == TiXmlNode::TINYXML_ELEMENT && node->ValueStr() == "enemies"){
            TiXmlNode* enemy_node = node->FirstChild();
            while (enemy_node != nullptr){
                int id = GetInt(enemy_node, "id");
                Ogre::Vector3 pos = Ogre::Vector3(
                  GetInt(enemy_node, "x"), GetInt(enemy_node, "y"), GetInt(enemy_node, "z")
                );
                const int row = GetInt(enemy_node, "row");
                bool visible = GetInt(enemy_node, "visible") == 1;
                bool targeteable = GetInt(enemy_node, "targeteable") == 1;
                bool active = GetInt(enemy_node, "main_script_active") == 1;
                std::string cover = GetString(enemy_node, "cover");
                BattleManager::getSingleton().AddEnemy(
                  id, pos, row, visible, targeteable, active, cover
                );
                enemy_node = enemy_node->NextSibling();
            }
        }
        node = node->NextSibling();
    }
}

