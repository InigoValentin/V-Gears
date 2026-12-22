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

#include <OgreSingleton.h>
#include <OgreString.h>
#include <vector>
#include "engine/Event.h"
#include "LuaIncludes.h"
#include "engine/Manager.h"

class Entity;

/**
 * Script identifier.
 */
struct ScriptId{

    /**
     * Constructor.
     */
    ScriptId(): entity(""), function(""){}

    /**
     * Entity name.
     */
    Ogre::String entity;

    /**
     * Function (script) name.
     */
    Ogre::String function;
};

/**
 * A script entity.
 */
struct ScriptEntity;

/**
 * A script queue.
 */
struct QueueScript{

    /**
     * Constructor.
     */
    QueueScript():
      function(""),
      argument1(""),
      argument2(""),
      argument3(""),
      priority(0),
      state(NULL),
      seconds_to_wait(0),
      wait(false),
      yield(false),
      frame_wait(false),
      replaced(false)
    {}

    /**
     * Function name.
     */
    Ogre::String function;

    /**
     * First function argument.
     */
    Ogre::String argument1;

    /**
     * Second function argument.
     */
    Ogre::String argument2;

    /**
     * Third function argument.
     */
    Ogre::String argument3;

    /**
     * Function priority.
     */
    int priority;

    /**
     * A request with a higher priority (a smaller number) has replaced the script, which was a
     * loop that was only polling something. It is removed in the next update.
     */
    bool replaced;

    /**
     * Current state.
     */
    lua_State* state;

    /**
     * State thread identifier.
     *
     * Used to store and delete thread.
     */
    int state_id;

    /**
     * Seconds to wait for completion.
     */
    float seconds_to_wait;

    /**
     * Indicates if the script completion should be waited for,
     */
    bool wait;

    /**
     * @todo Understand and document.
     */
    bool yield;

    /**
     * The script waits a frame (script:wait(0)) to go on with a loop, not for something to happen.
     *
     * The scripts that are behind it in the queue of its entity run in the meantime.
     */
    bool frame_wait;

    /**
     * The scripts that wait for this one to start.
     *
     * More than one script can wait: a request for a script that is already queued adds a
     * waiter to the queued one.
     */
    std::vector<ScriptId> paused_scripts_start;

    /**
     * The scripts that wait for this one to end.
     *
     * More than one script can wait: a request for a script that is already queued or running
     * adds a waiter to the existing one.
     */
    std::vector<ScriptId> paused_scripts_end;
};



class ScriptManager : public Manager, public Ogre::Singleton<ScriptManager>{

    public:

        /**
         * Script types.
         */
        enum Type{

            /**
             * System script.
             *
             * The script is triggered by a system event.
             */
            SYSTEM,

            /**
             * A field or world map entity script.
             *
             * The script belongs to any of the entities on a map.
             */
            ENTITY,

            /**
             * A UI element script.
             *
             * The script is triggered by a UI element (menu, cursor...)
             */
            UI,

            /**
             * A battle entity script.
             *
             * The script belongs to any of the entities on the battle.
             */
            BATTLE
        };

        /**
         * Function that adds the bindings of a module to the Lua state.
         */
        typedef void (*ModuleBinder)(lua_State* state);

        /**
         * Constructor.
         *
         * @param[in] module_binders Each one adds the bindings of a module before any script runs.
         */
        explicit ScriptManager(const std::vector<ModuleBinder>& module_binders = {});

        /**
         * Destructor.
         */
        virtual ~ScriptManager();

        /**
         * Handles an input event.
         *
         * @param[in] event The event to handle.
         */
        void Input(const VGears::Event& event) override;

        /**
         * Presses a button as the player would: the scripts get the event as they get the keys.
         * The tutorials of the menus play the game with it.
         *
         * @param[in] button The event, like CONFIRM or Up (see Config.ACTIONS and Config.CONTROLS).
         */
        void ScriptPressButton(const char* button);

        /**
         * Makes the scripts ignore the keys of the player, or listen to them again.
         *
         * @param[in] blocked True to ignore them.
         */
        void ScriptBlockInput(const bool blocked);

        /**
         * Updates the state of all scripts of a given type.
         *
         * @param[in] type Type of the scripts to update.
         */
        void Update(const Type type);

        /**
         * Updates the script in the manager with debug information.
         */
        void UpdateDebug() override;

        /**
         * Handles resizing events
         */
        void OnResize() override;

        /**
         * Clears all field information in the script manager.
         */
        void ClearField() override;

        /**
         * Clears all battle information in the script manager.
         */
        void ClearBattle() override;

        /**
         * Clears all world map information in the script manager.
         */
        void ClearWorld() override;

        /**
         * Runs a lua command string.
         *
         * No errors are handled, and nothing is returned
         *
         * @param[in] lua Lua string to run.
         */
        void RunString(const Ogre::String& lua);

        /**
         * Evaluates a lua expression that returns a string.
         *
         * @param[in] expression Lua expression, like "DebugTools.add_gil()".
         * @return The value of the expression, empty if it fails or is not a string.
         */
        Ogre::String EvaluateString(const Ogre::String& expression);

        /**
         * Evaluates a lua expression that returns a number.
         *
         * @param[in] expression Lua expression, like "Party.get_encounter_modifier()".
         * @param[in] default_value Value to return if the expression fails or is not a number.
         * @return The value of the expression.
         */
        float EvaluateNumber(const Ogre::String& expression, const float default_value);

        /**
         * Runs a lua file.
         *
         * No errors are handled, and nothing is returned
         *
         * @param[in] file Path to the lua file to run (relative to the data directory).
         */
        void RunFile(const Ogre::String& file);

        /**
         * Initializes Lua binds.
         *
         * It relates the command available in the field maps to C++ functions.
         */
        void InitBinds();

        /**
         * Initializes command bindings
         */
        void InitCmd();

        /**
         * Adds an entity to the manager.
         *
         * Usage depends on the currently active module. The entity will be added to the list of
         * entities of the module.
         *
         * @param[in] type Type of entity to add.
         * @param[in] entity_name The entity name.
         * @param[in] entity The entity to add.
         */
        void AddEntity(const Type type, const Ogre::String& entity_name, Entity* entity);

        /**
         * Deletes an entity from the manager.
         *
         * Usage depends on the currently active module. The entity will be removed from the list of
         * entities of the module. If there is no entity with name ENTITY_NAME and type TYPE,
         * nothing will be done.
         *
         * @param[in] type Type of the entity to remove.
         * @param[in] entity_name Name of the entity to remove.
         */
        void RemoveEntity(const Type type, const Ogre::String& entity_name);

        /**
         * Adds an script to an entity.
         *
         * Usage depends on the currently active module. The script will be added to the list of
         * scripts of the module.
         *
         * @param[in] entity_name Name of the entity to add a script to.
         * @param[in] function_name Name of the script to add.
         * @param[in] priority Script priority. Lower numbers have higher priority.
         */
        void AddEntityScript(
          const Ogre::String& entity_name, const Ogre::String& function_name, int priority
        );

        /**
         * Removes a script of an entity.
         *
         * @param[in] entity Entity whose script to remove.
         * @param[in] index Position of the script in the queue of the entity.
         */
        void RemoveEntityScript(ScriptEntity& entity, const size_t index);

        /**
         * Removes the top script of an entity.
         *
         * The entity must be in one of the currently active modules for it's script to be removed.
         *
         * @param[in] entity Entity whose first script to remove.
         */
        void RemoveEntityTopScript(ScriptEntity& entity);

        /**
         * Removes all the scripts of a field entity, except its update loop.
         *
         * @param[in] name Name of the entity.
         */
        void ScriptStopEntityScripts(const char* name);

        /**
         * Retrieves a table.
         *
         * The retrieved table depends on the currently active module.
         *
         * @param[in] type Type of script.
         * @param[in] name Script name.
         * @param[in] state Initial script state.
         * @return The table, or a nil reference if it doesn't exist.
         * @todo Understand and document.
         */
        sol::object GetTableByEntityName(
          const ScriptManager::Type type, const Ogre::String& name, lua_State* state
        ) const;

        /**
         * Retrieves a script from it's ID.
         *
         * @param[in] script Script ID.
         * @return The script with the corresponding ID, or nullptr if there is none.
         */
        QueueScript* GetScriptByScriptId(const ScriptId& script) const;

        /**
         * Retrieves a script entity by it's name and type.
         *
         * Usage depends on the currently active module. The entity will be searched among the
         * entities of the currently active module.
         *
         * @param[in] type Entity type.
         * @param[in] entity_name The entity name.
         * @return The entity by that type and name, or nullptr if there is no one that matches.
         */
        ScriptEntity* GetScriptEntityByName(const Type type, const Ogre::String& entity_name) const;

        /**
         * Checks if the script of an entity has a function, for example "on_cross".
         *
         * @param[in] entity_name The entity name.
         * @param[in] function Name of the function.
         * @return True if the entity script has that function.
         */
        bool EntityHasFunction(const Ogre::String& entity_name, const char* function) const;

        /**
         * Gets a short description of a battle unit (HP, MP, ATB and statuses) from the scripts
         * of the battle, for the debug overlay.
         *
         * @param[in] entity_name Name of the entity of the unit.
         * @return The description, empty if the entity is not a unit or there is no battle.
         */
        Ogre::String BattleUnitInfo(const Ogre::String& entity_name) const;

        /**
         * Retrieves the current script ID.
         *
         * @return The currently executing script ID.
         */
        const ScriptId GetCurrentScriptId() const;

        /**
         * continues the execution of a script.
         *
         * @param[in] script The ID of the script to resume.
         */
        void ContinueScriptExecution(const ScriptId& script);

        /**
         * Makes an script wait.
         *
         * @param[in] seconds Number of seconds to wait.
         * @todo Does it refer to the current script?
         */
        int ScriptWait(const float seconds);

        /**
         * Request an script execution.
         *
         * The script will execute only if it's not already being executed.
         *
         * @param[in] type Script type.
         * @param[in] entity Entity the scripts belong to.
         * @param[in] function Name of the function of the selected entity to execute.
         * @param[in] priority Execution priority.
         */
        void ScriptRequest(
          const Type type, const char* entity, const char* function, const int priority
        );

        /**
         * Request a synchronous script execution to start.
         *
         * @param[in] type Script type.
         * @param[in] entity Entity the scripts belong to.
         * @param[in] function Name of the function of the selected entity to execute.
         * @param[in] priority Execution priority.
         * @return -1 on success, 1 if the entity or the script don't exist.
         */
        int ScriptRequestStartSync(
          const Type type, const char* entity, const char* function, const int priority
        );

        /**
         * Request a synchronous script execution to end.
         *
         * @param[in] type Script type.
         * @param[in] entity Entity the scripts belong to.
         * @param[in] function Name of the function of the selected entity to execute.
         * @param[in] priority Execution priority.
         * @return -1 if the execution stops or if the script was not running,
         * 1 if the entity or the script don't exist.
         */
        int ScriptRequestEndSync(
          const Type type, const char* entity, const char* function, const int priority
        );

        /**
         * Request a script execution.
         *
         * @param[in] script_entity Entity the scripts belong to.
         * @param[in] function Name of the function of the selected entity to execute.
         * @param[in] priority Execution priority.
         * @param[in] argument1 First argument for the script.
         * @param[in] argument2 Second argument for the script.
         * @param[in] start_sync If true, the script will be started synchronously.
         * @param[in] end_sync @todo Understand and document.
         * @param[in] argument3 Third argument for the script.
         * @param[in] allow_duplicate If true, queue this call even if the same function is queued.
         * @param[in] replace_polling If true, the request removes the scripts of the entity with a
         * lower priority that are only polling.
         * @return True on success, false on error (i.e. if the entity or the script don't exist)
         */
        bool ScriptRequest(
          ScriptEntity* script_entity, const Ogre::String& function,
          const int priority, const Ogre::String& argument1,
          const Ogre::String& argument2, bool start_sync, bool end_sync,
          const Ogre::String& argument3 = "", bool allow_duplicate = false,
          bool replace_polling = true
        );

    private:

        /**
         * Indicates that the keys of the player are ignored.
         */
        bool input_blocked_ = false;

        /**
         * Updates the script while in a field.
         */
        void UpdateField() override;

        /**
         * Updates the scripts during a battle.
         */
        void UpdateBattle() override;

        /**
         * Updates the scripts while on the world map.
         */
        void UpdateWorld() override;

        /**
         * Removes the scripts that a request has replaced.
         *
         * @param[in] type Type of the entities.
         */
        void RemoveReplacedScripts(const Type type);

        /**
         * Sorts the queues of scripts that have changed, by priority.
         *
         * @param[in] type Type of the entities.
         */
        void SortQueues(const Type type);

        /**
         * Draws the queues of the entities, if the debug variable asks for it.
         */
        void DrawDebugQueues() const;

        /**
         * Runs the scripts of an entity that have to run this cycle.
         *
         * @param[in] entity Index of the entity.
         */
        void RunEntityScripts(const size_t entity);

        /**
         * Starts a script.
         *
         * @param[in] entity Index of the entity.
         * @param[in] index Position of the script in the queue.
         * @return True if the next script of the queue can run too.
         */
        bool StartScript(const size_t entity, const size_t index);

        /**
         * Continues a script that yielded.
         *
         * @param[in] entity Index of the entity.
         * @param[in] index Position of the script in the queue.
         * @return True if the next script of the queue can run too.
         */
        bool ResumeScript(const size_t entity, const size_t index);

        /**
         * Takes the value a script left on the stack of its thread, and empties it.
         *
         * @param[in] thread The thread of the script.
         * @return The value, or 0 if there is none.
         */
        static int TakeReturnValue(lua_State* thread);

        /**
         * Updates a script that has run according to what it returned: 0 if it finished, 1 to continue
         * in the next cycle and any other value if it waits for something.
         *
         * @param[in] entity Index of the entity.
         * @param[in] index Position of the script in the queue.
         * @param[in] value The value.
         * @return True if the next script of the queue can run too.
         */
        bool HandleReturnValue(const size_t entity, const size_t index, const int value);

        /**
         * Counts down the time a script waits.
         *
         * @param[in] entity Index of the entity.
         * @param[in] index Position of the script in the queue.
         */
        void CountDownWait(const size_t entity, const size_t index);

        /**
         * Looks for a script, later in a queue, that another script waits to start.
         *
         * @param[in] entity The entity.
         * @param[in,out] index Position in the queue. Left just before the script found.
         * @return True if there is one.
         */
        static bool SkipToWaitedScript(const ScriptEntity& entity, size_t& index);

        /**
         * Retrieves the names of the running script and of its entity, for the log.
         */
        Ogre::String CurrentScriptDescription() const;

        /**
         * Lua state.
         */
        lua_State* lua_state_;

        /**
         * The system script table name.
         */
        Ogre::String system_table_name_;

        /**
         * The entity script table name.
         */
        Ogre::String entity_table_name_;

        /**
         * The battle entity script table name.
         */
        Ogre::String battle_table_name_;

        /**
         * The UI script table name.
         */
        Ogre::String ui_table_name_;

        /**
         * The list of map entity scripts.
         */
        std::vector<ScriptEntity> script_entity_;

        /**
         * The current script ID.
         */
        ScriptId current_script_id_;
};

struct ScriptEntity{

    /**
     * Constructor.
     *
     *By default, the type is {@see ScriptManager::SYSTEM}.
     */
    ScriptEntity(): name(""), type(ScriptManager::SYSTEM), resort(false){}

    /**
     * The script name.
     */
    Ogre::String name;

    /**
     * The script type.
     */
    ScriptManager::Type type;

    /**
     * The script queue.
     */
    std::vector<QueueScript> queue;

    /**
     * @todo Understand and document.
     */
    bool resort;
};

