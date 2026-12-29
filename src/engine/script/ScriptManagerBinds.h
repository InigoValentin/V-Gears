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

#include "engine/BattleInterface.h"
#include "engine/WorldMapInterface.h"
#include "engine/ui/Console.h"
#include "common/Logger.h"
#include "engine/graphics/CameraManager.h"
#include "engine/entity/Entity.h"
#include "engine/entity/EntityManager.h"
#include "engine/audio/AudioManager.h"
#include "engine/input/InputManager.h"
#include "engine/save/SavemapHandler.h"
#include "engine/Timer.h"
#include "engine/ui/UiManager.h"
#include "engine/ui/UiWidget.h"
#include "engine/xml/XmlMapFile.h"
#include "engine/xml/XmlMapsFile.h"
#include "engine/ui/DialogsManager.h"
#include "engine/ui/TextHandler.h"
#include "engine/ApplicationInterface.h"
#include "engine/graphics/WindowSize.h"
#include "Version.h"

/**
 * Prints to the game console and to the log (the standard output goes nowhere on Android).
 *
 * @param[in] text The text to be printed.
 */
void ScriptPrint(const char* text){
    std::cout << "[SCRIPT] " << text << std::endl;
    Ogre::LogManager::getSingleton().logMessage(Ogre::String("[SCRIPT] ") + text);
    Console::getSingleton().AddTextToOutput(text);
}

/**
 * Changes the current map.
 *
 * Reads the data for the next map, initializes all it's entities, scripts, etc
 * and loads it.
 *
 * @param[in] text The new map name.
 */
void ScriptMap(const char* text){
    if (VGears::WorldMapInterface::Get() != nullptr) VGears::WorldMapInterface::Get()->Suspend();
  EntityManager::getSingleton().SetFieldModule();
    EntityManager::getSingleton().Clear();
    // The battle music and mode are set by the scripts of each field.
    AudioManager::getSingleton().ScriptSetBattleTrack(-1);
    if (VGears::BattleInterface::Get() != nullptr) VGears::BattleInterface::Get()->ScriptSetMode(0);
    XmlMapsFile xml("./game/field/maps/_fields.xml");
    Ogre::String file_name = xml.GetMapFileNameByName(text);
    XmlMapFile xml_map("./game/field/maps/" + file_name);
    xml_map.LoadMap();
}

void ScriptWorldMap(const int map, const unsigned int x, const unsigned int y){
    EntityManager::getSingleton().Clear();
    XmlMapFile xml_map("./game/field/maps/wm" + std::to_string(map) + ".xml");
    xml_map.LoadMap();
}

/**
 * Executes a script in the game console.
 *
 * It should not be related to the game itself. The script output will be
 * written to the game console.
 *
 * @param[in] text The script command to execute.
 */
void ScriptConsole(const char* text){
    Console::getSingleton().ExecuteCommand(text);
}

/**
 * Binds a yielding member function to a class table.
 *
 * sol2 v2.20.6 function wrappers don't understand sol::yielding_t, so
 * sol::yielding can't be used with new_usertype or set_function. The raw
 * stack pusher does support it, so the yielding closure is pushed manually
 * and set as a field of the class table.
 *
 * @param[in,out] table The class table to bind the function to.
 * @param[in] name Function name for scripts.
 * @param[in] function The member function to bind.
 */
template <typename F>
void BindYielding(sol::table& table, const char* name, F function){
    table.push();
    sol::stack::push(table.lua_state(), sol::yielding(function));
    lua_setfield(table.lua_state(), -2, name);
    lua_pop(table.lua_state(), 1);
}

void ScriptManager::InitBinds(){
    sol::state_view lua_view(lua_state_);
    sol::table lua = lua_view.globals();

    // Global functions.
    lua.set_function("print", &ScriptPrint);
    lua.set_function("map", &ScriptMap);
    lua.set_function("console", &ScriptConsole);

    // Individual entity commands.
    lua.new_usertype<Entity>(
      "Entity",
      "set_position", sol::overload(
        sol::resolve<void(const float, const float, const float)>(&Entity::ScriptSetPosition),
        sol::resolve<void(const float, const float, const float, const int)>(&Entity::ScriptSetPosition)
      ),
      "set_position_xy", &Entity::ScriptSetPositionXY,
      "move_by", &Entity::ScriptMoveBy,
      "get_position", &Entity::ScriptGetPosition,
      "get_name", &Entity::GetName,
      "set_rotation", &Entity::ScriptSetRotation,
      "get_rotation", &Entity::ScriptGetRotation,
      "set_solid_radius", &Entity::SetSolidRadius,
      "get_solid_radius", &Entity::GetSolidRadius,
      "set_solid", &Entity::SetSolid,
      "is_solid", &Entity::IsSolid,
      "set_talk_radius", &Entity::SetTalkRadius,
      "get_talk_radius", &Entity::GetTalkRadius,
      // Some old test script use this, its just an alias for SetTalkable:
      "set_interactable", &Entity::SetTalkable,
      "set_talkable", &Entity::SetTalkable,
      "is_talkable", &Entity::IsTalkable,
      "set_visible", &Entity::SetVisible,
      "set_scale", &Entity::ScriptSetScale,
      "set_model_rotation", &Entity::ScriptSetModelRotation,
      "set_blend", &Entity::ScriptSetBlend,
      "set_alpha", &Entity::ScriptSetAlpha,
      "set_texture", &Entity::ScriptSetTexture,
      "set_tint", &Entity::ScriptSetTint,
      "twist_bones", &Entity::ScriptTwistBones,
      "reset_look", &Entity::ScriptResetLook,
      "set_transparent", &Entity::ScriptSetTransparent,
      "set_colour_offset", &Entity::ScriptSetColourOffset,
      "set_eyes", &Entity::ScriptSetEyes,
      "set_blinking", &Entity::ScriptSetBlinking,
      "set_colour_fade", &Entity::ScriptSetColourFade,
      "set_shine", &Entity::ScriptSetShine,
      "set_part_visible", &Entity::ScriptSetPartVisible,
      "show_all_parts", &Entity::ScriptShowAllParts,
      "start_colour_fade", &Entity::ScriptStartColourFade,
      "get_bone_position", &Entity::ScriptGetBonePosition,
      "get_bone_end", &Entity::ScriptGetBoneEnd,
      "attach_model", sol::overload(
        [](Entity& entity, const char* model, const int bone){
            return entity.ScriptAttachModel(model, bone, 0.0f, 0.0f, 0.0f);
        },
        &Entity::ScriptAttachModel
      ),
      "is_visible", &Entity::IsVisible,
      "set_move_auto_speed", &Entity::SetMoveAutoSpeed,
      "get_move_auto_speed", &Entity::GetMoveAutoSpeed,
      "get_move_triangle_id", &Entity::ScriptGetMoveTriangleId,
      "set_move_triangle_id", &Entity::SetMoveTriangleId,
      "move_auto_rotation", &Entity::SetMoveAutoRotation,
      "move_auto_animation", &Entity::SetMoveAutoAnimation,
      "set_move_animations", &Entity::SetMoveAnimations,
      "stop_movement", &Entity::ScriptStopMovement,
      "move_to_position", &Entity::ScriptMoveToPosition,
      "move_to_entity", &Entity::ScriptMoveToEntity,
      "linear_to_position", &Entity::ScriptLinearToPosition,
      "jump_to_position", &Entity::ScriptJumpToPosition,
      "offset_to_position", &Entity::ScriptOffsetToPosition,
      "turn_to_entity", &Entity::ScriptTurnToEntity,
      "face_entity", &Entity::ScriptFaceEntity,
      "turn_to_direction", &Entity::ScriptTurnToDirection,
      "set_animation_speed", &Entity::ScriptSetAnimationSpeed,
      "play_animation", sol::overload(
        sol::resolve<void(const char*)>(&Entity::ScriptPlayAnimation),
        sol::resolve<void(const char*, const float, const float)>(&Entity::ScriptPlayAnimation)
      ),
      "play_animation_stop", sol::overload(
        sol::resolve<void(const char*)>(&Entity::ScriptPlayAnimationStop),
        sol::resolve<void(const char*, const float, const float)>(
          &Entity::ScriptPlayAnimationStop
        )
      ),
      "get_animation_length", &Entity::ScriptGetAnimationLength,
      "get_animation_count", &Entity::GetAnimationCount,
      "get_animation_name", &Entity::GetAnimationName,
      "play_animation_index", &Entity::ScriptPlayAnimationIndex,
      "set_default_animation", &Entity::ScriptSetDefaultAnimation,
      "play_animation_keep", &Entity::ScriptPlayAnimationKeep,
      "get_animation_time", &Entity::GetAnimationTime,
      "set_stand_animation", &Entity::ScriptSetStandAnimation,
      "set_walk_animation", &Entity::ScriptSetWalkAnimation,
      "set_run_animation", &Entity::ScriptSetRunAnimation,
      "set_direction_fixed", &Entity::ScriptSetDirectionFixed,
      "stop_animation", &Entity::ScriptStopAnimation,
      "set_default_animation_index", &Entity::ScriptSetDefaultAnimationIndex
    );
    sol::table entity_type = lua["Entity"];
    BindYielding(entity_type, "move_sync", &Entity::ScriptMoveSync);
    BindYielding(entity_type, "linear_sync", &Entity::ScriptLinearSync);
    BindYielding(entity_type, "jump_sync", &Entity::ScriptJumpSync);
    BindYielding(entity_type, "offset_sync", &Entity::ScriptOffsetSync);
    BindYielding(entity_type, "turn_sync", &Entity::ScriptTurnSync);
    BindYielding(entity_type, "kawai_sync", &Entity::ScriptKawaiSync);
    BindYielding(entity_type, "animation_sync", &Entity::ScriptAnimationSync);
    entity_type["BLEND_NORMAL"] = Entity::BLEND_NORMAL;
    entity_type["BLEND_ADDITIVE"] = Entity::BLEND_ADDITIVE;
    entity_type["BLEND_ALPHA"] = Entity::BLEND_ALPHA;
    entity_type["NONE"] = AT_NONE;
    entity_type["LINEAR"] = AT_LINEAR;
    entity_type["SMOOTH"] = AT_SMOOTH;
    entity_type["CLOCKWISE"] = TD_CLOCKWISE;
    entity_type["ANTICLOCKWISE"] = TD_ANTICLOCKWISE;
    entity_type["CLOSEST"] = TD_CLOSEST;
    entity_type["DIRECT"] = TD_DIRECT;
    entity_type["UP_TO_DOWN"] = LM_UP_TO_DOWN;
    entity_type["DOWN_TO_UP"] = LM_DOWN_TO_UP;
    entity_type["LEFT_TO_RIGHT"] = LM_LEFT_TO_RIGHT;
    entity_type["RIGHT_TO_LEFT"] = LM_RIGHT_TO_LEFT;

    // Entity individual point commands
    lua.new_usertype<EntityPoint>(
      "EntityPoint",
      "get_position", &EntityPoint::ScriptGetPosition,
      "get_rotation", &EntityPoint::ScriptGetRotation
    );

    // Commands for the entity manager, not related to any particular entity.
    lua.new_usertype<EntityManager>(
      "EntityManager",
      "set_paused", &EntityManager::ScriptSetPaused,
      "add_entity", &EntityManager::ScriptAddEntity,
      "add_entity_script", &EntityManager::ScriptAddEntityScript,
      "get_entity", &EntityManager::ScriptGetEntity,
      "get_entity_from_index", &EntityManager::GetEntityFromIndex,
      "get_entity_from_character_id", &EntityManager::GetEntityFromCharacterId,
      "get_entity_point", &EntityManager::ScriptGetEntityPoint,
      "set_player_entity", &EntityManager::ScriptSetPlayerEntity,
      "place_player_at_field_entry", &EntityManager::ScriptPlacePlayerAtFieldEntry,
      "set_field_pointer", &EntityManager::ScriptSetFieldPointer,
      "get_player_entity", &EntityManager::ScriptGetPlayerEntity,
      "unset_player_entity", &EntityManager::ScriptUnsetPlayerEntity,
      "player_lock", &EntityManager::ScriptPlayerLock,
      "set_line_slip", &EntityManager::ScriptSetLineSlip,
      "is_player_locked", &EntityManager::IsPlayerLocked,
      "set_player_default_run", &EntityManager::SetPlayerDefaultRun,
      "set_player_speed_scale", &EntityManager::ScriptSetPlayerSpeedScale,
      "set_background_movie", &EntityManager::ScriptSetBackgroundMovie,
      "set_field_display", &EntityManager::ScriptSetFieldDisplay,
      "random_encounters_on", &EntityManager::SetRandomEncounters,
      "set_encounter_table", &EntityManager::ScriptSetEncounterTable,
      "roll_encounter_battle", &EntityManager::ScriptRollEncounterBattle,
      "is_key_on", &EntityManager::IsKeyOn,
      "is_key_off", &EntityManager::IsKeyOff,
      "is_start_key_read", &EntityManager::IsStartKeyRead,
      "set_line", &EntityManager::ScriptSetLine,
      "set_entity_to_character", &EntityManager::SetEntityToCharacter,
      "clear_field", &EntityManager::ClearField
    );

    // Commands for the audio manager.
    lua.new_usertype<AudioManager>(
      "AudioManager",
      "play_music", &AudioManager::ScriptPlayMusic,
      "set_resume_music", &AudioManager::ScriptSetResumeMusic,
      "play_channel_sound", &AudioManager::ScriptPlayChannelSound,
      "stop_channel", &AudioManager::ScriptStopChannel,
      "set_channel_volume", &AudioManager::ScriptSetChannelVolume,
      "set_channel_pan", &AudioManager::ScriptSetChannelPan,
      "set_channel_pitch", &AudioManager::ScriptSetChannelPitch,
      "set_track_volume", &AudioManager::ScriptSetTrackVolume,
      "stop_sounds", &AudioManager::ScriptStopSounds,
      "play_sound", sol::overload(
        sol::resolve<void(const char*)>(&AudioManager::ScriptPlaySound),
        sol::resolve<void(const char*, const int)>(&AudioManager::ScriptPlaySound)
      ),
      // The scripts pass nil for the sounds the opcode doesn't use.
      "play_sounds", [](
        AudioManager& audio, sol::optional<std::string> name1, sol::optional<std::string> name2,
        sol::optional<std::string> name3, sol::optional<std::string> name4
      ){
          if (name1) audio.ScriptPlaySounds(
            name1->c_str(), name2 ? name2->c_str() : "", name3 ? name3->c_str() : "",
            name4 ? name4->c_str() : ""
          );
      },
      "get_track_id", &AudioManager::ScriptGetTrack,
      "get_battle_track_id", &AudioManager::ScriptGetBattleTrack,
      "set_battle_track_id", &AudioManager::ScriptSetBattleTrack,
      "play_music_once", &AudioManager::ScriptPlayMusicOnce,
      "end_battle_music", &AudioManager::EndBattleMusic,
      "change_music", &AudioManager::ScriptChangeMusic,
      "stop_music", &AudioManager::MusicStop,
      "is_music_playing", &AudioManager::ScriptIsMusicPlaying,
      "set_music_volume", &AudioManager::ScriptSetMusicVolume,
      "set_sound_volume", &AudioManager::ScriptSetSoundVolume,
      "play_loop_sound", &AudioManager::ScriptPlayLoopSound,
      "stop_loop_sound", &AudioManager::ScriptStopLoopSound,
      "set_music_scale", &AudioManager::ScriptSetMusicScale
    );

    // Commands for the input manager (controller settings).
    lua.new_usertype<InputManager>(
      "InputManager",
      "set_game_event_keys", &InputManager::ScriptSetGameEventKeys,
      "get_game_event_keys", &InputManager::ScriptGetGameEventKeys,
      "get_default_game_event_keys", &InputManager::ScriptGetDefaultGameEventKeys,
      "capture_next_key", &InputManager::ScriptCaptureNextKey,
      "is_game_event_pressed", &InputManager::IsGameEventPressed
    );

    // Commands for the camera manager.
    lua.new_usertype<CameraManager>(
      "CameraManager",
      "set_camera", &CameraManager::ScriptSetCamera,
      "project_to_ui", &CameraManager::ScriptProjectToUi,
      "get_view", &CameraManager::ScriptGetView,
      "set_battle_projection", &CameraManager::SetBattleProjection
    );

    // Commands for the savemap handler.
    lua.new_usertype<SavemapHandler>(
      "SavemapHandler",
      "release", &SavemapHandler::Release,
      "get_current_savemap", &SavemapHandler::GetCurrentSavemap,
      "get_savemap", &SavemapHandler::GetSavemap,
      "clear_contents", &SavemapHandler::ClearContents,
      "set_data", &SavemapHandler::SetData,
      "set_control_key", &SavemapHandler::SetControlKey,
      "set_window_colours", &SavemapHandler::SetWindowColours,
      "set_money", &SavemapHandler::SetMoney,
      "set_game_time", &SavemapHandler::SetGameTime,
      "set_countdown_time", &SavemapHandler::SetCountdownTime,
      "set_key_item", &SavemapHandler::SetKeyItem,
      "set_party", &SavemapHandler::SetParty,
      "set_item", &SavemapHandler::SetItem,
      "set_materia", &SavemapHandler::SetMateria,
      "set_e_skill_materia", &SavemapHandler::SetESkillMateria,
      "set_materia_stash", &SavemapHandler::SetMateriaStash,
      "set_e_skill_materia_stash", &SavemapHandler::SetESkillMateriaStash,
      "set_location", &SavemapHandler::SetLocation,
      "set_setting", &SavemapHandler::SetSetting,
      "set_character_info", &SavemapHandler::SetCharacterInfo,
      "set_character_stat", &SavemapHandler::SetCharacterStat,
      "set_character_limit_learned", &SavemapHandler::SetCharacterLimitLearned,
      "set_character_materia", &SavemapHandler::SetCharacterMateria,
      "set_character_e_skill_materia", &SavemapHandler::SetCharacterESkillMateria,
      "set_character_status", &SavemapHandler::SetCharacterStatus,
      "save", sol::resolve<bool(unsigned int, bool)>(&SavemapHandler::Save),
      "is_slot_empty", &SavemapHandler::IsSlotEmpty,
      "get_slot_control_key", sol::overload(
        &SavemapHandler::GetSlotControlKey,
        // Registered under the same name in the original bindings.
        &SavemapHandler::GetSlotWindowCornerColourComponent
      ),
      "get_slot_window_colour", &SavemapHandler::GetSlotWindowCornerColourComponent,
      "is_slot_setting_set", &SavemapHandler::IsSlotSettingSet,
      "get_slot_setting", &SavemapHandler::GetSlotSetting,
      "get_slot_money", &SavemapHandler::GetSlotMoney,
      "get_slot_game_time", &SavemapHandler::GetSlotGameTime,
      "get_slot_countdown_time", &SavemapHandler::GetSlotCountdownTime,
      "get_slot_party_member", &SavemapHandler::GetSlotPartyMember,
      "get_slot_item_at_pos_id", &SavemapHandler::GetSlotItemAtPosId,
      "get_slot_item_at_pos_qty", &SavemapHandler::GetSlotItemAtPosQty,
      "get_slot_key_item", &SavemapHandler::GetSlotKeyItem,
      "get_slot_materia_at_pos_id", &SavemapHandler::GetSlotMateriaAtPosId,
      "get_slot_materia_at_pos_ap", &SavemapHandler::GetSlotMateriaAtPosAp,
      "is_slot_materia_at_pos_e_skill", &SavemapHandler::IsSlotMateriaAtPosESkill,
      "is_slot_materia_at_pos_e_skill_learned",
        &SavemapHandler::IsSlotMateriaAtPosESkillLearned,
      "get_slot_stash_at_pos_id", &SavemapHandler::GetSlotStashAtPosId,
      "get_slot_stash_at_pos_ap", &SavemapHandler::GetSlotStashAtPosAp,
      "is_slot_stash_at_pos_e_skill", &SavemapHandler::IsSlotStashAtPosESkill,
      "is_slot_stash_at_pos_e_skill_learned",
        &SavemapHandler::IsSlotStashAtPosESkillLearned,
      "get_slot_location_x", &SavemapHandler::GetSlotLocationX,
      "get_slot_location_y", &SavemapHandler::GetSlotLocationY,
      "get_slot_location_z", &SavemapHandler::GetSlotLocationZ,
      "get_slot_location_triangle", &SavemapHandler::GetSlotLocationTriangle,
      "get_slot_location_angle", &SavemapHandler::GetSlotLocationAngle,
      "get_slot_location_field", &SavemapHandler::GetSlotLocationField,
      "get_slot_location_name", &SavemapHandler::GetSlotLocationName,
      "get_slot_character_char_id", &SavemapHandler::GetSlotCharacterCharId,
      "get_slot_character_name", &SavemapHandler::GetSlotCharacterName,
      "get_slot_character_level", &SavemapHandler::GetSlotCharacterLevel,
      "get_slot_character_kills", &SavemapHandler::GetSlotCharacterKills,
      "is_slot_character_enabled", &SavemapHandler::IsSlotCharacterEnabled,
      "is_slot_character_locked", &SavemapHandler::IsSlotCharacterLocked,
      "is_slot_character_back_row", &SavemapHandler::IsSlotCharacterBackRow,
      "get_slot_character_exp", &SavemapHandler::GetSlotCharacterExp,
      "get_slot_character_exp_to_next", &SavemapHandler::GetSlotCharacterExpToNext,
      "get_slot_character_limit_level", &SavemapHandler::GetSlotCharacterLimitLevel,
      "get_slot_character_limit_bar", &SavemapHandler::GetSlotCharacterLimitBar,
      "get_slot_character_weapon_id", &SavemapHandler::GetSlotCharacterWeaponId,
      "get_slot_character_armor_id", &SavemapHandler::GetSlotCharacterArmorId,
      "get_slot_character_accessory_id", &SavemapHandler::GetSlotCharacterAccessoryId,
      "get_slot_character_stat_base", &SavemapHandler::GetSlotCharacterStatBase,
      "get_slot_character_stat_extra", &SavemapHandler::GetSlotCharacterStatExtra,
      "get_slot_character_limit_uses", &SavemapHandler::GetSlotCharacterLimitUses,
      "is_slot_character_limit_learned", &SavemapHandler::IsSlotCharacterLimitLearned,
      "get_slot_character_materia_id", &SavemapHandler::GetSlotCharacterMateriaId,
      "get_slot_character_materia_ap", &SavemapHandler::GetSlotCharacterMateriaAp,
      "get_slot_character_materia_e_skill", &SavemapHandler::IsSlotCharacterMateriaESkill,
      "get_slot_character_materia_e_skill_learned",
        &SavemapHandler::IsSlotCharacterMateriaESkillLearned,
      "get_slot_data", &SavemapHandler::GetSlotData
    );

    // 2D background and camera commands
    lua.new_usertype<Background2D>(
      "Background2D",
      "autoscroll_to_entity", &Background2D::ScriptAutoScrollToEntity,
      "scroll_to_player", &Background2D::ScriptScrollToPlayer,
      "scroll_to_entity", &Background2D::ScriptScrollToEntity,
      "scroll_to_position", &Background2D::ScriptScrollToPosition,
      "offset", &Background2D::ScriptOffset,
      "area_on", &Background2D::ScriptAreaOn,
      "area_off", &Background2D::ScriptAreaOff,
      "area_clear", &Background2D::ScriptAreaClear,
      "palette_store", &Background2D::ScriptPaletteStore,
      "palette_load", &Background2D::ScriptPaletteLoad,
      "palette_copy", &Background2D::ScriptPaletteCopy,
      "palette_multiply", &Background2D::ScriptPaletteMultiply,
      "palette_add", &Background2D::ScriptPaletteAdd,
      "palette_add_colors", &Background2D::ScriptPaletteAddColors,
      "palette_copy_colors", &Background2D::ScriptPaletteCopyColors,
      "palette_rotate", &Background2D::ScriptPaletteRotate,
      "area_roll", &Background2D::ScriptAreaRoll,
      "shake", &Background2D::ScriptShake,
      "set_layer_depth", &Background2D::ScriptSetLayerDepth,
      "set_layer_scroll", &Background2D::ScriptSetLayerScroll,
      "play_animation_looped", &Background2D::ScriptPlayAnimationLooped,
      "play_animation_once", &Background2D::ScriptPlayAnimationOnce
    );
    // Coloured fades of the screen
    lua.new_usertype<ScreenFade>(
      "ScreenFade",
      "fade", &ScreenFade::ScriptFade,
      "nfade", &ScreenFade::ScriptNFade
    );
    // Movies
    lua.new_usertype<MoviePlayer>(
      "MoviePlayer",
      "set", &MoviePlayer::ScriptSet,
      "set_disk", &MoviePlayer::ScriptSetDisk,
      "stop", &MoviePlayer::ScriptStop,
      "set_lock", &MoviePlayer::ScriptSetLock,
      "set_fade_at_end", &MoviePlayer::ScriptSetFadeAtEnd,
      "use_movie_camera", &MoviePlayer::ScriptUseMovieCamera,
      "get_frame", &MoviePlayer::ScriptGetFrame,
      "is_playing", &MoviePlayer::ScriptIsPlaying
    );
    sol::table movie_player_type = lua["MoviePlayer"];
    BindYielding(movie_player_type, "play", &MoviePlayer::ScriptPlay);
    sol::table screen_fade_type = lua["ScreenFade"];
    BindYielding(screen_fade_type, "wait", &ScreenFade::ScriptWait);

    sol::table background_type = lua["Background2D"];
    BindYielding(background_type, "scroll_sync", &Background2D::ScriptScrollSync);
    BindYielding(background_type, "animation_sync", &Background2D::ScriptAnimationSync);
    background_type["NONE"] = AT_NONE;
    background_type["LINEAR"] = AT_LINEAR;
    background_type["SMOOTH"] = AT_SMOOTH;

    // Walkmesh commands
    lua.new_usertype<Walkmesh>(
      "Walkmesh",
      "lock_walkmesh", &Walkmesh::LockWalkmesh,
      "is_locked", &Walkmesh::IsLocked
    );

    // Text handler commands
    lua.new_usertype<TextHandler>(
      "TextHandler",
      "set_character_name", &TextHandler::SetCharacterName,
      "set_party", &TextHandler::SetParty,
      "load_world_texts", &TextHandler::LoadWorldTexts,
      "get_dialog_text", &TextHandler::GetDialogText
    );

    // Dialog commands
    lua.new_usertype<DialogsManager>(
      "Dialog",
      "dialog_open", &DialogsManager::OpenDialog,
      "set_numeric", &DialogsManager::SetNumeric,
      "set_number", &DialogsManager::SetNumber,
      "update_timer", &DialogsManager::UpdateTimer,
      "set_message_speed", &DialogsManager::SetMessageSpeed,
      "set_mode", &DialogsManager::SetMode,
      "dialog_set_text", &DialogsManager::SetText,
      "show_message", &DialogsManager::ShowScriptMessage,
      "show_text_at", &DialogsManager::ScriptShowTextAt,
      "dialog_close", &DialogsManager::Hide,
      "dialog_move", &DialogsManager::ScriptMove,
      "dialog_reset", &DialogsManager::ScriptReset,
      "set_variable", &DialogsManager::SetVariable,
      "set_clickable", &DialogsManager::SetClickable,
      "set_cursor", &DialogsManager::SetCursor,
      "get_cursor", &DialogsManager::GetCursor,
      "is_closed", &DialogsManager::IsClosed,
      "set_map_name", &DialogsManager::ScriptSetMapName,
      "get_map_name", &DialogsManager::GetMapName
    );
    sol::table dialog_type = lua["Dialog"];
    BindYielding(dialog_type, "dialog_wait_for_close", &DialogsManager::Sync);
    dialog_type["SOLID"] = MSL_SOLID;
    dialog_type["TRANSPARENT"] = MSL_TRANSPARENT;
    dialog_type["NONE"] = MSL_NONE;

    // UI widget commands
    lua.new_usertype<UiWidget>(
      "UiWidget",
      "set_visible", &UiWidget::SetVisible,
      "is_visible", &UiWidget::IsVisible,
      "play_animation", sol::overload(
        sol::resolve<void(const char*)>(&UiWidget::ScriptPlayAnimation),
        sol::resolve<void(const char*, const float, const float)>(
          &UiWidget::ScriptPlayAnimation
        )
      ),
      "play_animation_stop", sol::overload(
        sol::resolve<void(const char*)>(&UiWidget::ScriptPlayAnimationStop),
        sol::resolve<void(const char*, const float, const float)>(
          &UiWidget::ScriptPlayAnimationStop
        )
      ),
      "set_default_animation", &UiWidget::ScriptSetDefaultAnimation,
      "set_colour", &UiWidget::SetColour,
      "set_colours", &UiWidget::SetColours,
      "set_alpha", &UiWidget::SetAlpha,
      "set_x", &UiWidget::SetX,
      "set_y", &UiWidget::SetY,
      "set_z", &UiWidget::SetZ,
      "get_width", &UiWidget::ScriptGetWidth,
      "set_width", sol::overload(&UiWidget::ScriptSetWidth, &UiWidget::SetWidth),
      "get_height", &UiWidget::ScriptGetHeight,
      "set_height", sol::overload(&UiWidget::ScriptSetHeight, &UiWidget::SetHeight),
      "set_text", &UiWidget::SetText,
      "set_image", &UiWidget::SetImage,
      "set_image_region", &UiWidget::SetImageRegion,
      "set_additive", &UiWidget::SetAdditive
    );
    sol::table ui_widget_type = lua["UiWidget"];
    BindYielding(ui_widget_type, "animation_sync", &UiWidget::ScriptAnimationSync);

    // UI manager commands. Use to get a specific widget.
    lua.new_usertype<UiManager>(
      "UiManager",
      "get_widget", &UiManager::ScriptGetWidget,
      "set_widget_on_top", &UiManager::ScriptSetWidgetOnTop,
      "set_window_colours", &UiManager::SetWindowColours
    );

    // Timer command. To show a in-game timer.
    lua.new_usertype<Timer>(
      "Timer",
      "get_game_time_total", &Timer::GetGameTimeTotal,
      "set_timer", &Timer::SetGameTimer,
      "get_timer", &Timer::GetGameTimer,
      "set_play_time", &Timer::SetPlayTime,
      "get_play_time", &Timer::GetPlayTime
    );

    // Commands that control script execution
    lua.new_usertype<ScriptManager>(
      "Script",
      "request", sol::resolve<void(
        const ScriptManager::Type, const char*, const char*, const int
      )>(&ScriptManager::ScriptRequest),
      "stop_entity_scripts", &ScriptManager::ScriptStopEntityScripts,
      "press_button", &ScriptManager::ScriptPressButton,
      "block_input", &ScriptManager::ScriptBlockInput
    );
    sol::table script_type = lua["Script"];
    BindYielding(script_type, "wait", &ScriptManager::ScriptWait);
    BindYielding(script_type, "request_start_sync", &ScriptManager::ScriptRequestStartSync);
    BindYielding(script_type, "request_end_sync", &ScriptManager::ScriptRequestEndSync);
    script_type["SYSTEM"] = ScriptManager::SYSTEM;
    script_type["ENTITY"] = ScriptManager::ENTITY;
    script_type["UI"] = ScriptManager::UI;

    // Register all command handlers
    lua["input_manager"] = InputManager::getSingletonPtr();
    lua["camera_manager"] = CameraManager::getSingletonPtr();
    lua["entity_manager"] = EntityManager::getSingletonPtr();
    lua["audio_manager"] = AudioManager::getSingletonPtr();
    lua["savemap_manager"] = SavemapHandler::getSingletonPtr();
    lua["background2d"] = EntityManager::getSingletonPtr()->GetBackground2D();
    lua["screen_fade"] = EntityManager::getSingletonPtr()->GetScreenFade();
    lua["movie_player"] = EntityManager::getSingletonPtr()->GetMoviePlayer();
    lua["walkmesh"] = EntityManager::getSingletonPtr()->GetWalkmesh();
    lua["text_manager"] = TextHandler::getSingletonPtr();
    lua["dialog"] = DialogsManager::getSingletonPtr();
    lua["ui_manager"] = UiManager::getSingletonPtr();
    lua["timer"] = Timer::getSingletonPtr();
    lua["script"] = this;
    // The version of V-Gears, as in "0.7.0".
    lua["VGEARS_VERSION"] = std::string(VGEARS_VERSION);
    // The game window. The sizes are asked to the window system, which answers later.
    lua.create_named(
      "display",
      "is_full_screen", [](){
          return IsWindowFullScreen(VGears::ApplicationInterface::Get()->getRenderWindow());
      },
      "set_full_screen", [](const bool full_screen){
          SetWindowFullScreen(VGears::ApplicationInterface::Get()->getRenderWindow(), full_screen);
      },
      // True when the game runs on Android, where the game always fills the screen.
      "is_android", [](){
#ifdef __ANDROID__
          return true;
#else
          return false;
#endif
      }
    );
}
