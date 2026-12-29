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

#include <map>
#include <string>
#include <tuple>
#include <vector>
#include <OgreManualObject.h>
#include <OgreSingleton.h>
#include "Enemy.h"
#include "engine/BattleInterface.h"
#include "engine/Event.h"
#include "engine/Manager.h"
#include "engine/xml/XmlBattleCharactersFile.h"
#include "engine/xml/XmlBattleScenesFile.h"
#include "engine/xml/XmlAttackFile.h"

/**
 * The battle manager.
 */
class BattleManager :
  public Manager, public Ogre::Singleton<BattleManager>, public VGears::BattleInterface{

    public:

        /**
         * Possible battle layouts.
         */
        enum LAYOUT{

            /**
             * Normal battle.
             *
             * Party facing enemies, all ATBs filled at random, they start filling at the battle
             * start.
             */
            NORMAL = 0,

            /**
             * Preemptive attack.
             *
             * Enemies are facing backwards, their ATBs start empty and only start to fill after an
             * attack or after a set amount of time. PArty starts with full ATBs.
             */
            PREEMPTIVE = 1,

            /**
             * Party attacked from the back.
             *
             * Party members are facing backwards, with their rows reversed. Their ATBs are empty
             * and only start to fill after an attack or after a set amount of time. Enemies start
             * with full ATBs.
             */
            BACK_ATTACK = 2,

            /**
             * Party surrounds the enemy.
             *
             * Party members alternated on both sides of the battle. They are considered front row
             * for offense and back row for defense. Their ATBs start full. Party-targeted commands
             * only target one side. Enemies in the middle, facing in a random direction. Their
             * ATBs start with a random amount. When attacked, an enemy turns to the attacker.
             */
            SIDE_ATTACK = 3,

            /**
             * Enemies surrounds the party.
             *
             * Enemies alternated on both sides of the battle. They are considered front row for
             * offense and back row for defense. Their ATBs start full. Multiple-targeted commands
             * only target one side. Party members in the middle, facing in a random direction.
             * Their ATBs start with a random amount. When attacked, they turn to the attacker.
             */
            PINCER_ATTACK = 4,

            /**
             * Reserved for scripted battles with only one character.
             *
             * Works the same as {@see NORMAL}. In the original game, it's used for the Yuffie
             * pagoda battles and Cloud's last battle against sephiroth
             */
            SOLO = 5,

            /**
             * Unknown.
             *
             * Never used in the original game.
             */
            UNKNOWN_0 = 6,

            /**
             * Unknown.
             *
             * Never used in the original game.
             */
            UNKNOWN_1 = 7,

            /**
             * Locked formation.
             *
             * Same as {@see NORMAL}, but every party member and enemy is forced in the front row,
             * and the "Change" command is disabled.
             */
            LOCKED = 8,
        };

        /**
         * Item earned during the battle.
         */
        struct Spoil {

            /**
             * Item ID.
             */
            unsigned int id;

            /**
             * Item quantity.
             */
            unsigned int qty;
        };

        /**
         * A battle camera settings.
         */
        struct BattleCamera{

            /**
             * Camera ID.
             */
            unsigned int id;

            /**
             * Camera location.
             */
            Ogre::Vector3 location;

            /**
             * Camera orientation.
             *
             * It's not an angle, or a rotation. but the coordinates the camera points at.
             */
            Ogre::Vector3 orientation;
        };

        /**
         * Constructor.
         */
        BattleManager();

        /**
         * Destructor.
         */
        virtual ~BattleManager();

        /**
         * Handles an input event.
         *
         * @param[in] event Event to handle.
         */
        void Input(const VGears::Event& event) override;

        /**
         * Updates the battle in the manager with debug information.
         *
         * It's automatically called from {@see Update}.
         */
        void UpdateDebug() override;

        /**
         * Handles resizing events
         */
        void OnResize() override;

        /**
         * Clears all field information in the battle manager.
         *
         * Does nothing.
         */
        void ClearField() override;

        /**
         * Clears all battle information in the battle manager.
         */
        void ClearBattle() override;

        /**
         * Clears all world map information in the battle manager.
         */
        void ClearWorld() override;

        /**
         * Starts a battle.
         *
         * If something of the battle can't be loaded (for example, the model of an enemy), the
         * battle is cancelled and the game stays where it was.
         *
         * @param id Battle ID.
         * @return True if the battle has started.
         */
        bool StartBattle(const unsigned int id);

        /**
         * Brings the enemies of the next formation into the current battle, instead of the ones
         * that were there.
         *
         * The party, the background and the music stay. For the battles that are followed by
         * another one (the Hundred Gunner and the Heli Gunner).
         *
         * To be called from Lua scripts.
         *
         * @return False if there is no next formation or it can't be loaded. In the second case the
         * battle is left without enemies.
         */
        bool ContinueBattle();

        /**
         * Ends the current battle.
         */
        void EndBattle();

        /**
         * Retrieves the list of enemies.
         *
         * @return The list of enemies.
         */
        std::vector<Enemy> GetEnemies() const;

        /**
         * Adds an enemy to the manager for the next battle.
         *
         * @param[in] id Enemy ID.
         * @param[in] pos Enemy position (x, y, z).
         * @param[in] row Formation row of the enemy, 1 for the front one.
         * @param[in] visible Indicates enemy visibility.
         * @param[in] targeteable Indicates if the enemy can be targeted.
         * @param[in] active Indicates whether the enemy main script is active or not.
         * @param[in] cover Cover binary flags string.
         */
        void AddEnemy(
          const unsigned int id, const Ogre::Vector3 pos, const unsigned int row, const bool visible,
          const bool targeteable, const bool active, const std::string cover
        );

        /**
         * Retrieves the number of enemies in the battle.
         *
         * To be called from Lua scripts.
         *
         * @return The number of enemies in the battle formation.
         */
        unsigned int ScriptGetEnemyCount() const;

        /**
         * Retrieves an enemy.
         *
         * To be called from Lua scripts.
         *
         * @param[in] index The enemy index, 0 based. must be lower than reported by
         * {@see ScriptGetEnemyCount}.
         * @return The enemy at the selected indes, nullptr if it doesn't exists.
         */
        Enemy* ScriptGetEnemy(const unsigned int index);

        /**
         * Adds an attack model to the battle.
         *
         * @param[in] id Attack model ID.
         * @param[in] model Model name, without path or extension.
         * @param[in] pos Model position.
         * @param[in] orientation Model orientation.
         * @param[in] animation Initial animation name for the model. If empty or null, the first
         * available animation will be used.
         */
        void AddAttackModel(
          const unsigned int id, const std::string model, const Ogre::Vector3 pos,
          const Ogre::Degree orientation, const std::string animation
        );

        /**
         * Adds an attack model to the battle.
         *
         * Simplified version of {@see AddAttackModel}, to be used from Lua scripts.
         *
         * @param[in] id Attack model ID.
         * @param[in] model Model name, without path or extension.
         * @param[in] x Model position, X coordinate.
         * @param[in] y Model position, Y coordinate.
         * @param[in] z Model position, Z coordinate.
         * @param[in] orientation Model orientation.
         * @param[in] animation Initial animation name for the model. If empty or null, the first
         * available animation will be used.
         */
        void ScriptAddAttackModel(
          const unsigned int id, const char* model, const float x, const float y, const float z,
          const int orientation, const char* animation
        );

        /**
         * Adds a mesh of a visual effect to the battle scene.
         *
         * The meshes come from the installer, in game/battle/models/effects. The entity can be moved,
         * scaled and blended from the scripts, and should be removed with
         * {@see ScriptRemoveEffectModel} when the effect ends.
         *
         * @param[in] model Model name, without path or extension, like "magic_faira_1". A name
         * with a folder, like "attacks/cyvadat" for a summon, is looked for in game/battle/models.
         * @param[in] x Position, X coordinate.
         * @param[in] y Position, Y coordinate.
         * @param[in] z Position, Z coordinate.
         * @param[in] scale Scale, relative to the size of attack models. 1 is the original size.
         * @return Name of the new entity, empty if it couldn't be created.
         */
        std::string ScriptAddEffectModel(
          const char* model, const float x, const float y, const float z, const float scale
        );

        /**
         * Removes an effect mesh added with {@see ScriptAddEffectModel}.
         *
         * @param[in] name Name of the entity.
         */
        void ScriptRemoveEffectModel(const char* name);

        /**
         * Creates a mesh that the scripts fill with triangles, for the effects that are made of
         * geometry calculated every frame (like the ground of some summons).
         *
         * Use {@see ScriptSetDynamicMesh} to give it triangles and {@see ScriptRemoveDynamicMesh}
         * to remove it. The meshes that are left are removed when the battle ends.
         *
         * @param[in] texture Image to put on the triangles, a name of a resource (like
         * effects/common_rock_c.png in the battle models, or battle_fx/common_graund.png in the
         * images). Empty for no texture.
         * @param[in] blend 0 for opaque triangles, 1 for additive blending, 2 for alpha blending and 3 for
         * subtractive blending.
         * @return Name of the mesh, empty if it couldn't be created.
         */
        std::string ScriptCreateDynamicMesh(const char* texture, const int blend);

        /**
         * Sets the triangles of a mesh, replacing the previous ones.
         *
         * @param[in] name Name of the mesh.
         * @param[in] vertices Vertices of the triangles, 9 numbers each, 3 vertices per triangle:
         * x, y, z (scene position), u, v (position in the texture, 0 to 1), and r, g, b, a (colour,
         * 0 to 1). Empty to show nothing.
         */
        void ScriptSetDynamicMesh(const char* name, std::vector<float> vertices);

        /**
         * Removes a mesh created with {@see ScriptCreateDynamicMesh}.
         *
         * @param[in] name Name of the mesh.
         */
        void ScriptRemoveDynamicMesh(const char* name);

        /**
         * Sets the battle layout.
         *
         * @param[in] layout The battle layout. {@see LAYOUT}. When one of the unknowns is
         * specified, the normal will be applied.
         */
        void SetLayout(const LAYOUT layout);

        /**
         * Retrieves the battle layout.
         *
         * To be called from Lua scripts.
         *
         * @return The layout, as in {@see LAYOUT}, as an integer.
         */
        int ScriptGetLayout() const;

        /**
         * Retrieves the formation ID of the next battle.
         *
         * To be called from Lua scripts.
         *
         * @return The next battle formation ID, -1 if there is none.
         */
        int GetNextFormationId() const;

        /**
         * Sets the battle mode flags for the next battles (the BTLMD field opcode).
         *
         * To be called from Lua scripts. The flags are: 0x80 no results screens, 0x40 arena, 0x20 no
         * victory music, 0x08 can't escape, 0x04 preemptive attack, 0x02 timed battle and 0x100
         * disable game over. They are kept until they are set again or the field changes.
         *
         * @param[in] mode The flags.
         */
        void ScriptSetMode(const int mode) override;

        /**
         * Retrieves the battle mode flags.
         *
         * To be called from Lua scripts.
         *
         * @return The flags, as in {@see ScriptSetMode}.
         */
        int GetMode() const;

        /**
         * Retrieves the ID of the current battle formation.
         *
         * To be called from Lua scripts.
         *
         * @return The formation ID, -1 if there is none.
         */
        int GetFormationId() const;

        /**
         * Retrieves the escape difficulty of the battle.
         *
         * To be called from Lua scripts.
         *
         * @return Values between 0 and 1 (both included), from easy to hard. -1 if the battle
         * can't be escaped from.
         */
        float GetEscapeDifficulty() const;

        /**
         * Checks if the battle can start as preemptive.
         *
         * @return False if preemptive attacks are disabled for this battle.
         */
        bool IsPreemptiveAllowed() const;

        /**
         * Sets if preemptive attacks are disabled for the battle.
         *
         * @param[in] disabled True to disable preemptive attacks.
         */
        void SetPreemptiveDisabled(const bool disabled);

        /**
         * Checks if the victory pose must be shown.
         *
         * To be called from Lua scripts.
         */
        bool ShowVictoryPose() const;

        /**
         * Checks if the spoils screens must be shown.
         *
         * To be called from Lua scripts.
         */
        bool ShowSpoils() const;

        /**
         * Changes the model of a party member during a battle (Vincent's forms).
         *
         * The new model takes the place of the current one, which is hidden. The entity, model and
         * animation prefix of the member are the ones of the new model from then on.
         *
         * To be called from Lua scripts.
         *
         * @param[in] index The party member index, 0 based.
         * @param[in] model File name of the model, without extension, as in "sj_vincent_gallian_beast". An
         * empty one goes back to the model of the start of the battle.
         */
        void ScriptSetPartyModel(const unsigned int index, const char* model);

        /**
         * Shows or hides an enemy model.
         *
         * To be called from Lua scripts.
         *
         * @param[in] index The enemy index, 0 based.
         * @param[in] visible True to show the enemy model, false to hide it.
         */
        void ScriptSetEnemyVisible(const unsigned int index, const bool visible);

        /**
         * Retrieves the name of the entity of an enemy.
         *
         * To be called from Lua scripts.
         *
         * @param[in] index The enemy index, 0 based.
         * @return The entity name, empty if the index is not valid.
         */
        std::string ScriptGetEnemyEntityName(const unsigned int index) const;

        /**
         * Retrieves the name of the entity of a party member.
         *
         * To be called from Lua scripts.
         *
         * @param[in] index The party position, 0 based (the same as in the party).
         * @return The entity name, empty if there is no one in that position.
         */
        std::string ScriptGetPartyEntityName(const unsigned int index) const;

        /**
         * Retrieves the prefix used in the animation names of a party member model.
         *
         * To be called from Lua scripts.
         *
         * @param[in] index The party position, 0 based (the same as in the party).
         * @return The animation prefix (the model name first two letters), empty if there is no
         * one in that position.
         */
        std::string ScriptGetPartyAnimationPrefix(const unsigned int index) const;

        /**
         * Retrieves the model name of a party member, without path or extension (as in
         * "rt_cloud").
         *
         * To be called from Lua scripts.
         *
         * @param[in] index The party position, 0 based (the same as in the party).
         * @return The model name, empty if there is no one in that position.
         */
        std::string ScriptGetPartyModelName(const unsigned int index) const;

        /**
         * Retrieves the data of an attack.
         *
         * Attack files are read the first time they are needed.
         *
         * @param[in] id Attack ID.
         * @return The attack data, nullptr if there is no such attack.
         */
        const AttackData* GetAttackData(const int id);

        /**
         * Checks if there is attack data for an attack, without logging an error if there isn't.
         *
         * To be called from Lua scripts.
         *
         * @param[in] id Attack ID.
         * @return True if there is an attack file for the attack.
         */
        bool HasAttackData(const int id);

        /**
         * Sets the battle formation ID.
         *
         * @param[in] id Battle formation ID. Negative values to clean the manager.
         */
        void SetFormationId(const int id);

        /**
         * Sets the battle formation ID for the next battle, if any.
         *
         * If set, a new battle will happen when this one is over, instead of returning to the
         * field.
         *
         * @param[in] id Next battle formation ID. Negative values if none.
         */
        void SetNextFormationId(const int id);

        /**
         * Sets escaping data for the battle.
         *
         * @param[in] difficulty Values between 0 and 1 (exclusive) set the escaping difficulty
         * from easy to hard. 0 Means the battle can be escaped instantly. Any other value means
         * the battle can't be escaped from.
         */
        void SetEscapeability(const float difficulty);

        /**
         * Sets the battle to show or skip the victory pose.
         */
        void SetSkipVictoryPose(const bool skip);

        /**
         * Sets the battle to show or skip the spoils screens.
         */
        void SetSkipSpoils(const bool skip);

        /**
         * Sets the battle location.
         *
         * @param[in] id Location ID.
         * @param[in] name Location name, for debug purposes only. Can be empty or null.
         */
        void SetLocation(const int id, const Ogre::String name);

        /**
         * Indicates if the battle is an arena battle.
         *
         * @param[in] arena True for arena battles, false for every other battles.
         */
        void SetArenaBattle(const bool arena);

        /**
         * Adds a formation that can follow the current arena battle.
         *
         * @param[in] id Formation ID. Negative values are ignored.
         */
        void AddArenaCandidate(const int id);

        /**
         * Tells if the current battle is an arena battle.
         */
        bool IsArenaBattle() const;

        /**
         * Gets the formations that can follow the current arena battle.
         */
        const std::vector<int>& GetArenaCandidates() const;

        /**
         * Sets the initial camera.
         *
         * Can be set before configuring the camera, but if the battle starts and this index is
         * invalid, it's undefined behavior.
         *
         * @param[in] id ID of the initial camera.
         */
        void SetInitialCamera(const unsigned int id);

        /**
         * Sets the camera script of the start of the battle.
         *
         * @param[in] id ID of the script, -1 for none.
         */
        void SetIntroCamera(const int id);

        /**
         * Gets the camera script of the start of the battle.
         *
         * @return ID of the script, -1 if there is none.
         */
        int ScriptGetIntroCamera() const;

        /**
         * Changes the battle camera to one of the cameras of the formation.
         *
         * To be called from Lua scripts.
         *
         * @param[in] index Camera index, 0 based.
         * @return The number of cameras of the formation. The camera isn't changed if the index is
         * not valid.
         */
        int ScriptSetCamera(const int index);

        /**
         * Gets the position of a camera of the formation and the point it looks at.
         *
         * @param index Index of the camera.
         * @return X, Y and Z of the position and of the point it looks at, all zero if the camera
         * doesn't exist.
         */
        std::tuple<float, float, float, float, float, float> ScriptGetCamera(const int index);

        /**
         * Places the battle camera at any position, for the cameras of the effects.
         *
         * Use {@see ScriptSetCamera} to go back to one of the cameras of the formation.
         * To be called from Lua scripts.
         *
         * @param[in] x Camera position, X coordinate.
         * @param[in] y Camera position, Y coordinate.
         * @param[in] z Camera position, Z coordinate.
         * @param[in] look_x Point the camera looks at, X coordinate.
         * @param[in] look_y Point the camera looks at, Y coordinate.
         * @param[in] look_z Point the camera looks at, Z coordinate.
         */
        void ScriptSetCameraPosition(
          const float x, const float y, const float z,
          const float look_x, const float look_y, const float look_z
        );

        /**
         * Adds a camera for the next battle.
         *
         * @param[in] id Camera ID.
         * @param[in] pos Camera position (x, y, z).
         * @param[in] dir Camera orientation (a point the camera will point to).
         */
        void AddCamera(
          const unsigned int id, const Ogre::Vector3 pos, const Ogre::Vector3 dir
        );

    private:

        /**
         * Counter to give names to effect entities.
         */
        unsigned int next_effect_id_ = 0;

        /**
         * A mesh made of triangles that change, with the data needed to destroy it.
         */
        struct DynamicMesh{
            Ogre::ManualObject* object = nullptr;
            Ogre::String material;
            bool filled = false;
        };

        /**
         * The meshes made by {@see ScriptCreateDynamicMesh}, by name.
         */
        std::map<std::string, DynamicMesh> dynamic_meshes_;

        /**
         * Destroys all the meshes made by {@see ScriptCreateDynamicMesh}.
         */
        void ClearDynamicMeshes();

        /**
         * Loads the formation and the party of the battle that is starting.
         *
         * @throw std::exception If the battle can't be loaded.
         */
        void LoadBattle();

        /**
         * Indicates if the current battle was loaded completely.
         */
        bool battle_loaded_ = false;

        /**
         * Indicates that the formation being loaded follows the one of the battle in progress.
         */
        bool continuing_ = false;

        /**
         * Indicates if the battle camera has been started.
         */
        bool camera_started_ = false;

        /**
         * Loads the party members into the battle.
         *
         * @throw std::exception If a member can't be loaded.
         */
        void LoadParty();

        /**
         * Logs the state of the camera.
         *
         * @param[in] title Text to start the message with.
         */
        void LogCamera(const std::string& title) const;

        /**
         * Model rotations, in degrees, to face the party, the enemies, or the left or right side
         * of the battle camera.
         */
        static const int FACING_TO_PARTY;
        static const int FACING_TO_ENEMIES;
        static const int FACING_TO_LEFT;
        static const int FACING_TO_RIGHT;

        /**
         * Updates the manager while in the field.
         *
         * It does nothing
         */
        void UpdateField() override;

        /**
         * Updates the manager during a battle.
         */
        void UpdateBattle() override;

        /**
         * Frames left until the initial battle camera is checked and set again.
         */
        int camera_check_frames_ = 0;

        /**
         * Battle mode flags, set by the field scripts. {@see ScriptSetMode}
         */
        int battle_mode_ = 0;

        /**
         * Updates manager while in the world map.
         *
         * It does nothing
         */
        void UpdateWorld() override;

        /**
         * Depth (Y coordinate) of the party in normal battles.
         */
        static const float PARTY_Y;

        /**
         * Distance between party members.
         */
        static constexpr float PARTY_SPACING = 6.0f;

        /**
         * Distance from the center to each side in side attacks.
         */
        static const float SIDE_DISTANCE;

        /**
         * Distance between the party members that share a side in side attacks.
         */
        static const float SIDE_SPACING;

        /**
         * Scale factor for battle enemy models: the one of the positions of the battle (the original units are
         * 255 times smaller than the ones of the scene).
         */
        static const float ENEMY_SCALE;

        /**
         * Scale factor for battle character models.
         */
        static const float PARTY_SCALE;

        /**
         * Scale factor for battle attack and spell models.
         */
        static const float ATTACK_SCALE;

        /**
         * The scene node.
         */
        Ogre::SceneNode* scene_node_;

        /**
         * The current battle formation ID.
         */
        int formation_id_;

        /**
         * The battle formation ID for the next battle, if any.
         */
        int next_formation_id_;

        // TODO: Location
        //BattleLocation location_;

        // TODO: Camera list
        std::vector<BattleCamera> camera_;

        /**
         * Default camera ID
         */
        unsigned int initial_camera_;

        /**
         * Camera script of the start of the battle.
         */
        int intro_camera_;

        /**
         * Battle layout.
         */
        LAYOUT layout_;

        /**
         * Difficulty to escape the battle.
         */
        float escape_difficulty_;

        /**
         * Indicates if the current battle is an arena one.
         */
        bool arena_battle_;

        /**
         * The formations that can follow the current arena battle.
         */
        std::vector<int> arena_candidates_;

        /**
         * Indicates if the victory pose must be shown at the battle end.
         */
        bool show_victory_pose_;

        /**
         * Indicates if the spoils screens must be shown at the battle end.
         */
        bool show_spoils_;

        /**
         * True if the current battle started in the world map.
         */
        bool battle_from_world_ = false;

        /**
         * Indicates if the battle can be preemptive (not if it will definitely be).
         */
        bool preemptive_;

        /**
         * Money earned during the current battle.
         */
        unsigned int money_;

        /**
         * List of items earned during the battle.
         */
        std::vector<Spoil> spoil_;

        /**
         * List of enemies for the battle.
         */
        std::vector<Enemy> enemies_;

        /**
         * Names of the entities of the enemies in the battle, in the same order as the enemies.
         */
        std::vector<std::string> enemy_entity_name_;

        /**
         * Names of the entities of the party members, by party position. Empty if no one is in
         * that position.
         */
        std::vector<std::string> party_entity_name_;

        /**
         * Animation prefixes of the party members models, by party position.
         */
        std::vector<std::string> party_animation_prefix_;

        /**
         * Model names of the party members, by party position, without path or extension.
         */
        std::vector<std::string> party_model_name_;

        /**
         * Entities and models of the party members at the start of the battle, for the ones that change.
         */
        std::vector<std::string> party_base_entity_name_;
        std::vector<std::string> party_base_model_name_;

        /**
         * File names of the attacks by ID, loaded the first time an attack is requested.
         */
        std::map<int, std::string> attack_index_;

        /**
         * Indicates if {@see attack_index_} has been loaded.
         */
        bool attack_index_loaded_ = false;

        /**
         * Attacks already read.
         */
        std::map<int, AttackData> attack_cache_;

        /**
         * Map of playable character models.
         */
        std::vector<XmlBattleCharactersFile::BattleCharacter> character_model_map_;

        /**
         * Map of battle scene models.
         */
        std::vector<XmlBattleScenesFile::BattleScene> scene_model_map_;

        /**
         * List of party members in the battle.
         */
        // TODO std::vector<Player> party_;

};
