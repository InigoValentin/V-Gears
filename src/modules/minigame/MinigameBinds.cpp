/*
 * Copyright (C) 2026 The V-Gears Team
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

#include "modules/minigame/MinigameBinds.h"
#include "engine/script/LuaIncludes.h"
#include "modules/minigame/HighwayModule.h"
#include "modules/minigame/ChocoboModule.h"
#include "modules/minigame/SnowboardModule.h"
#include "modules/minigame/SubmarineModule.h"

namespace VGears{

    namespace{

        /** The numbers of a list of the scripts, from 1 on. */
        std::vector<int> Numbers(const sol::table& table){
            std::vector<int> numbers;
            if (!table.valid()) return numbers;
            for (size_t i = 1; i <= table.size(); ++ i) numbers.push_back(table.get_or(i, 0));
            return numbers;
        }
    }

    namespace{

        Ogre::ColourValue Colour(const sol::table& table){
            const std::vector<int> c = Numbers(table);
            if (c.size() < 3) return Ogre::ColourValue::White;
            return Ogre::ColourValue(c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f);
        }

        std::vector<float> Floats(const sol::table& table){
            std::vector<float> numbers;
            if (!table.valid()) return numbers;
            for (size_t i = 1; i <= table.size(); ++ i) numbers.push_back(table.get_or(i, 0.0f));
            return numbers;
        }

        /** The tables of SnowboardData.ride. */
        SnowboardRide::Tables RideTables(const sol::table& ride){
            SnowboardRide::Tables tables;
            tables.regions = Numbers(ride["regions"]);
            tables.bounces = Numbers(ride["bounces"]);
            tables.camera_modes = Numbers(ride["camera_modes"]);
            tables.sounds = Numbers(ride["sounds"]);
            tables.script_buttons = Numbers(ride["script_buttons"]);
            // Data installed by an older version has no goal states.
            if (ride["goal_states"].valid()) tables.goal_states = Numbers(ride["goal_states"]);
            const std::vector<float> base = Floats(ride["base"]);
            for (size_t i = 0; i < tables.base.size() && i < base.size(); ++ i) tables.base[i] = base[i];
            return tables;
        }

        /**
         * A rider: SnowboardData.ride.riders has its scripts and the poses its states use, SnowboardRiders its
         * parts and poses.
         *
         * @param objects The model of each part.
         */
        SnowboardRide::Rider Rider(const sol::table& ride, const sol::table& recorded, std::vector<int>& objects){
            SnowboardRide::Rider rider;
            const std::vector<int> state_poses = Numbers(ride["poses"]);
            for (size_t i = 0; i < rider.state_poses.size() && i < state_poses.size(); ++ i)
                rider.state_poses[i] = state_poses[i];
            const sol::table scripts = ride["scripts"];
            if (scripts.valid()){
                for (size_t state = 1; state <= scripts.size(); ++ state){
                    const std::vector<int> bytes = Numbers(scripts[state]);
                    std::vector<std::array<int, 4>> script;
                    for (size_t i = 0; i + 3 < bytes.size(); i += 4)
                        script.push_back({bytes[i], bytes[i + 1], bytes[i + 2], bytes[i + 3]});
                    rider.scripts.push_back(script);
                }
            }
            objects.clear();
            const sol::table parts = recorded["parts"];
            if (parts.valid()){
                for (size_t part = 1; part <= parts.size(); ++ part){
                    const sol::table entry = parts[part];
                    objects.push_back(entry.get_or("object", 0));
                }
            }
            const sol::table poses = recorded["poses"];
            if (poses.valid()){
                for (size_t pose = 1; pose <= poses.size(); ++ pose){
                    const std::vector<float> numbers = Floats(poses[pose]);
                    std::vector<SnowboardRide::Placement> placements;
                    for (size_t i = 0; i + 11 < numbers.size(); i += 12){
                        SnowboardRide::Placement placement;
                        placement.rotation = Ogre::Matrix3(
                          numbers[i], numbers[i + 1], numbers[i + 2], numbers[i + 3], numbers[i + 4], numbers[i + 5],
                          numbers[i + 6], numbers[i + 7], numbers[i + 8]
                        );
                        placement.position = Ogre::Vector3(numbers[i + 9], numbers[i + 10], numbers[i + 11]);
                        placements.push_back(placement);
                    }
                    rider.poses.push_back(placements);
                }
            }
            return rider;
        }

        /** The rules of SnowboardObjects.rules. */
        SnowboardCourseObjects::Rules ObjectRules(const sol::table& table){
            SnowboardCourseObjects::Rules rules;
            rules.recover_frames = table.get_or("recover_frames", 0);
            rules.reach = table.get_or("reach", 0);
            rules.fast_speed = table.get_or("fast_speed", 0);
            rules.crash_speed = table.get_or("crash_speed", 0);
            rules.slow_crash_factor = table.get_or("slow_crash_factor", 0.0f);
            rules.story_side_factor = table.get_or("story_side_factor", 0.0f);
            rules.gold_saucer_side_factor = table.get_or("gold_saucer_side_factor", 0.0f);
            return rules;
        }

        /** The objects of a course of SnowboardObjects. */
        std::vector<SnowboardCourseObjects::Object> CourseObjects(const sol::table& course){
            std::vector<SnowboardCourseObjects::Object> objects;
            const sol::table list = course.get_or("objects", sol::table());
            if (!list.valid()) return objects;
            for (size_t i = 1; i <= list.size(); ++ i){
                const sol::table entry = list[i];
                SnowboardCourseObjects::Object object;
                object.block = entry.get_or("block", 0);
                object.persistent = entry.get_or("persistent", false);
                const std::vector<int> models = Numbers(entry.get_or("models", sol::table()));
                for (size_t m = 0; m < object.models.size() && m < models.size(); ++ m) object.models[m] = models[m];
                const std::vector<int> place = Numbers(entry.get_or("place", sol::table()));
                for (size_t p = 0; p < object.place.size() && p < place.size(); ++ p) object.place[p] = place[p];
                const std::vector<int> origin = Numbers(entry.get_or("origin", sol::table()));
                for (size_t p = 0; p < object.origin.size() && p < origin.size(); ++ p) object.origin[p] = origin[p];
                const std::vector<int> angles = Numbers(entry.get_or("angles", sol::table()));
                for (size_t p = 0; p < object.angles.size() && p < angles.size(); ++ p) object.angles[p] = angles[p];
                // The motions are numbered from 1 in the script.
                object.motion = entry.get_or("motion", 0) - 1;
                object.radius = entry.get_or("radius", 0);
                object.above = entry.get_or("above", 0);
                object.below = entry.get_or("below", 0);
                const std::vector<int> reactions = Numbers(entry.get_or("reactions", sol::table()));
                for (size_t r = 0; r < object.reactions.size() && r < reactions.size(); ++ r)
                    object.reactions[r] = reactions[r];
                object.kind = entry.get_or("kind", 0u);
                object.hidden = entry.get_or("hidden", false);
                object.counter = entry.get_or("counter", 0);
                object.tint = entry.get_or("tint", -1);
                object.time_attack = entry.get_or("time_attack", false);
                object.points = entry.get_or("points", 0);
                object.sound = entry.get_or("sound", 0);
                const std::string special = entry.get_or("special", std::string());
                if (special == "time_attack") object.special = SnowboardCourseObjects::TIME_ATTACK;
                else if (special == "boost") object.special = SnowboardCourseObjects::BOOST;
                const std::vector<float> rotation = Floats(entry.get_or("rotation", sol::table()));
                const std::vector<float> position = Floats(entry.get_or("position", sol::table()));
                if (rotation.size() == 9 && position.size() == 3){
                    object.drawn = true;
                    object.rotation = Ogre::Matrix3(
                      rotation[0], rotation[1], rotation[2], rotation[3], rotation[4], rotation[5], rotation[6],
                      rotation[7], rotation[8]
                    );
                    object.position = Ogre::Vector3(position[0], position[1], position[2]);
                }
                objects.push_back(object);
            }
            return objects;
        }

        /** What an object does frame by frame, from a table of SnowboardObjects. */
        SnowboardCourseObjects::Track ObjectTrack(const sol::table& table){
            SnowboardCourseObjects::Track track;
            // The change of the models, and the pieces that it makes, come after the checks.
            if (!table.valid()) return track;
            track.angles = Numbers(table.get_or("angles", sol::table()));
            track.position = Numbers(table.get_or("position", sol::table()));
            track.radius = Numbers(table.get_or("radius", sol::table()));
            track.follows = Numbers(table.get_or("follows", sol::table()));
            track.visible = Numbers(table.get_or("visible", sol::table()));
            track.by_x = Floats(table.get_or("by_x", sol::table()));
            track.by_z = Floats(table.get_or("by_z", sol::table()));
            const size_t frames = track.radius.size();
            // A track that doesn't fit is not used.
            const bool fits = track.angles.size() == frames * 3 && track.position.size() == frames * 3
              && track.follows.size() == frames && track.visible.size() == frames
              && (track.by_x.empty() || (track.by_x.size() == frames * 3 && track.by_z.size() == frames * 3));
            track.sounds = Numbers(table.get_or("sounds", sol::table()));
            track.models = Numbers(table.get_or("models", sol::table()));
            if (!track.models.empty() && track.models.size() != frames * 2) track.models.clear();
            const sol::table pieces = table.get_or("pieces", sol::table());
            if (pieces.valid()){
                for (size_t i = 1; i <= pieces.size(); ++ i){
                    const sol::table entry = pieces[i];
                    SnowboardCourseObjects::Piece piece;
                    piece.spawn = entry.get_or("spawn", 0);
                    const std::vector<int> models = Numbers(entry.get_or("models", sol::table()));
                    const std::vector<int> angles = Numbers(entry.get_or("angles", sol::table()));
                    const std::vector<int> offset = Numbers(entry.get_or("offset", sol::table()));
                    piece.track = ObjectTrack(entry.get_or("track", sol::table()));
                    // A piece needs its models on each frame.
                    if (models.size() != 2 || angles.size() != 3 || offset.size() != 3) continue;
                    if (piece.track.Frames() == 0 || piece.track.models.size() != piece.track.Frames() * 2) continue;
                    for (int c = 0; c < 2; ++ c) piece.models[c] = models[c];
                    for (int c = 0; c < 3; ++ c){
                        piece.angles[c] = angles[c];
                        piece.offset[c] = offset[c];
                    }
                    track.pieces.push_back(piece);
                }
            }
            return fits ? track : SnowboardCourseObjects::Track();
        }

        /** The motions of a course of SnowboardObjects. */
        std::vector<SnowboardCourseObjects::Motion> Motions(const sol::table& course){
            std::vector<SnowboardCourseObjects::Motion> motions;
            const sol::table list = course.get_or("motions", sol::table());
            if (!list.valid()) return motions;
            for (size_t i = 1; i <= list.size(); ++ i){
                const sol::table entry = list[i];
                SnowboardCourseObjects::Motion motion;
                motion.idle = ObjectTrack(entry.get_or("idle", sol::table()));
                motion.period = motion.idle.Frames() != 0 ? entry.get_or("period", 0) : 0;
                if (motion.period != static_cast<int>(motion.idle.Frames())) motion.period = 0;
                motion.soft = ObjectTrack(entry.get_or("soft", sol::table()));
                motion.hard = ObjectTrack(entry.get_or("hard", sol::table()));
                motion.hard_back = ObjectTrack(entry.get_or("hard_back", sol::table()));
                motion.near_track = ObjectTrack(entry.get_or("near", sol::table()));
                motion.near_base = entry.get_or("near_base", 0.0f);
                motion.near_speed = entry.get_or("near_speed", 0.0f);
                motions.push_back(motion);
            }
            return motions;
        }

        /** How the balloons of a course of SnowboardObjects move. */
        SnowboardCourseObjects::Balloons Balloons(const sol::table& course){
            SnowboardCourseObjects::Balloons balloons;
            const sol::table table = course.get_or("balloons", sol::table());
            if (!table.valid()) return balloons;
            balloons.kind = table.get_or("kind", 0u);
            balloons.first_model = table.get_or("first_model", 0);
            balloons.frame_shift = table.get_or("frame_shift", 0);
            balloons.frame_mask = table.get_or("frame_mask", 0);
            balloons.bob_shift = table.get_or("bob_shift", 0);
            const sol::table textures = table.get_or("textures", sol::table());
            if (textures.valid()){
                // The materials of the textures of the models.
                for (size_t i = 1; i <= textures.size(); ++ i)
                    balloons.textures.push_back("snowboard/" + textures.get_or(i, std::string()));
            }
            const sol::table tints = table.get_or("tints", sol::table());
            if (tints.valid()){
                for (size_t i = 1; i <= tints.size(); ++ i) balloons.tints.push_back(tints.get_or(i, 0u));
            }
            return balloons;
        }

        /** The gates of a course of SnowboardObjects: the course that each block starts. */
        std::map<int, int> Gates(const sol::table& course){
            std::map<int, int> gates;
            const sol::table table = course.get_or("gates", sol::table());
            if (!table.valid()) return gates;
            for (size_t i = 1; i <= table.size(); ++ i){
                const sol::table gate = table.get_or(i, sol::table());
                if (gate.valid()) gates[gate.get_or("block", -1)] = gate.get_or("course", 0);
            }
            return gates;
        }

        /** The sky of SnowboardData.sky, with the bands of a version and the panorama if it has one. */
        SnowboardSky::Settings Sky(const sol::table& sky, const bool story){
            SnowboardSky::Settings settings;
            if (story){
                const sol::table panorama = sky.get_or("panorama", sol::table());
                if (panorama.valid())
                    for (size_t i = 1; i <= panorama.size(); ++ i) settings.panorama.push_back(panorama.get_or(i, std::string()));
            }
            settings.panorama_width = sky.get_or("panorama_width", 0);
            settings.angle_shift = sky.get_or("angle_shift", 0);
            settings.panorama_top = sky.get_or("panorama_top", 0);
            settings.strip_width = sky.get_or("strip_width", 0);
            settings.strip_height = sky.get_or("strip_height", 0);
            settings.band_offset = sky.get_or("band_offset", 0);
            const sol::table bands = sky.get_or(story ? "story_bands" : "gold_saucer_bands", sol::table());
            if (bands.valid()){
                for (size_t i = 1; i <= bands.size(); ++ i){
                    const sol::table entry = bands[i];
                    SnowboardSky::Band band;
                    band.top = entry.get_or("top", 0);
                    band.height = entry.get_or("height", 0);
                    band.top_colour = Colour(entry.get_or("top_colour", sol::table()));
                    band.bottom_colour = Colour(entry.get_or("bottom_colour", sol::table()));
                    settings.bands.push_back(band);
                }
            }
            const sol::table clear = sky.get_or("clear", sol::table());
            if (clear.valid() && clear.size() >= 3)
                settings.clear = Ogre::ColourValue(clear.get_or(1, 1.0f), clear.get_or(2, 1.0f), clear.get_or(3, 1.0f));
            return settings;
        }
    }

    void BindMinigameModule(lua_State* state){
        sol::state_view lua(state);
        lua.new_usertype<HighwayModule>(
          "highway_module_type",
          "clear", &HighwayModule::Clear,
          "set_rule", &HighwayModule::SetRule,
          "add_model", &HighwayModule::AddModel,
          "add_animation", &HighwayModule::AddAnimation,
          "set_name", &HighwayModule::SetName,
          "add_stretch", &HighwayModule::AddStretch,
          "add_surface", &HighwayModule::AddSurface,
          "add_surface_tile", &HighwayModule::AddSurfaceTile,
          "add_piece", &HighwayModule::AddPiece,
          "add_switch", &HighwayModule::AddSwitch,
          "set_piece_name", &HighwayModule::SetPieceName,
          "add_asphalt", &HighwayModule::AddAsphalt,
          "add_barrier", &HighwayModule::AddBarrier,
          "set_background", &HighwayModule::SetBackground,
          "set_scales", &HighwayModule::SetScales,
          "add_path", &HighwayModule::AddPath,
          "add_path_frame", &HighwayModule::AddPathFrame,
          "add_camera_event", &HighwayModule::AddCameraEvent,
          "set_camera_fov", &HighwayModule::SetCameraFov,
          "set_ending", &HighwayModule::SetEnding,
          "start", &HighwayModule::Start,
          "stop", &HighwayModule::Stop,
          "is_finished", &HighwayModule::IsFinished,
          "get_score", &HighwayModule::GetScore,
          "get_health", &HighwayModule::GetHealth,
          "get_frame", &HighwayModule::GetFrame
        );
        lua["highway_module"] = HighwayModule::getSingletonPtr();
        lua.new_usertype<SnowboardModule>(
          "snowboard_module_type",
          "clear", &SnowboardModule::Clear,
          "add_block", [](
            SnowboardModule& module, const sol::table& header, const sol::table& points, const sol::table& colours,
            const sol::table& triangles
          ){
              const std::vector<int> numbers = Numbers(header);
              std::array<int, 4> fields{};
              for (size_t i = 0; i < fields.size() && i < numbers.size(); ++ i) fields[i] = numbers[i];
              return module.AddBlock(fields, Numbers(points), Numbers(colours), Numbers(triangles));
          },
          "add_track", [](
            SnowboardModule& module, const int previous, const int next_1, const int next_2, const sol::table& blocks,
            const sol::table& positions, const sol::table& yaws, const sol::table& scenery
          ){
              return module.AddTrack(
                previous, next_1, next_2, Numbers(blocks), Numbers(positions), Numbers(yaws), Numbers(scenery)
              );
          },
          "set_poles", [](SnowboardModule& module, const int model, const sol::table& points){
              module.SetPoles(model, Numbers(points));
          },
          "set_sky", [](SnowboardModule& module, const sol::table& sky, const bool story){
              module.SetSky(Sky(sky, story));
          },
          "set_block_ride", [](SnowboardModule& module, const int block, const sol::table& measures, const sol::table& ground){
              return module.SetBlockRide(block, Numbers(measures), Numbers(ground));
          },
          "set_track_ride", [](
            SnowboardModule& module, const int track, const sol::table& flags, const bool closed,
            const sol::optional<sol::table>& ahead
          ){
              return module.SetTrackRide(track, Numbers(flags), closed, ahead ? Numbers(*ahead) : std::vector<int>());
          },
          "set_objects", [](SnowboardModule& module, const sol::table& course, const sol::table& rules){
              module.SetObjects(
                ObjectRules(rules), Numbers(course.get_or("track_starts", sol::table())), CourseObjects(course),
                Balloons(course), Gates(course), Motions(course)
              );
          },
          "set_ride_constant", &SnowboardModule::SetRideConstant,
          "set_ride_tables", [](SnowboardModule& module, const sol::table& ride){
              module.SetRideTables(RideTables(ride));
          },
          "set_rider", [](SnowboardModule& module, const sol::table& ride, const sol::table& recorded){
              std::vector<int> objects;
              const SnowboardRide::Rider rider = Rider(ride, recorded, objects);
              module.SetRider(rider, objects);
              return !rider.poses.empty() && !rider.scripts.empty() && objects.size() == rider.poses[0].size();
          },
          "start", &SnowboardModule::Start,
          "stop", &SnowboardModule::Stop,
          "is_finished", &SnowboardModule::IsFinished,
          "get_time", &SnowboardModule::GetTime,
          "is_timing", &SnowboardModule::IsTiming,
          "get_speed", &SnowboardModule::GetSpeed,
          "get_frame", &SnowboardModule::GetFrame,
          "get_points", &SnowboardModule::GetPoints,
          "get_hits", &SnowboardModule::GetHits,
          "is_time_attack", &SnowboardModule::IsTimeAttack,
          "get_course", &SnowboardModule::GetCourse,
          "restart", &SnowboardModule::Restart,
          "is_past_goal", &SnowboardModule::IsPastGoal,
          "is_stopped", &SnowboardModule::IsStopped,
          "set_rider_state", &SnowboardModule::SetRiderState,
          "set_paused", &SnowboardModule::SetPaused,
          "is_flying_in", &SnowboardModule::IsFlyingIn,
          "skip_intro", &SnowboardModule::SkipIntro
        );
        lua["snowboard_module"] = SnowboardModule::getSingletonPtr();
        lua.new_usertype<SubmarineModule>(
          "submarine_module_type",
          "clear", &SubmarineModule::Clear,
          "add_model", [](SubmarineModule& module, const sol::table& points, const sol::table& triangles, const sol::table& colours){
              module.AddModel(Numbers(points), Numbers(triangles), Numbers(colours));
          },
          "set_map", [](SubmarineModule& module, const sol::table& rows){
              std::vector<std::string> map;
              for (size_t i = 1; i <= rows.size(); ++ i) map.push_back(rows[i].get<std::string>());
              module.SetMap(map);
          },
          "add_ship", [](SubmarineModule& module, const int model, const int x, const int y, const int z){
              module.AddShip(model, {x, y, z});
          },
          "set_nodes", [](SubmarineModule& module, const sol::table& points){
              std::vector<SubmarineEnemies::Node> nodes;
              for (size_t i = 1; points[i].valid(); ++ i){
                  const sol::table point = points[i];
                  SubmarineEnemies::Node node;
                  node.cell = {point[1].get<int>(), point[2].get<int>(), point[3].get<int>()};
                  node.radius = point[5].get<int>();
                  node.next = point[7].get<int>();
                  nodes.push_back(node);
              }
              module.SetNodes(nodes);
          },
          "add_enemy", [](SubmarineModule& module, const int model, const int x, const int y, const int z, const int pitch,
            const int yaw, const int speed, const int target_speed, const int node, const int health){
              module.AddEnemy(model, {x, y, z}, pitch, yaw, speed, target_speed, node, health);
          },
          "set_ship", [](SubmarineModule& module, const sol::table& ship){
              SubmarineShip::Settings settings;
              settings.speeds = Numbers(ship["speeds"]);
              const sol::table responses = ship["responses"];
              for (size_t i = 0; i < settings.responses.size(); ++ i) settings.responses[i] = Numbers(responses[i + 1]);
              const sol::table constants = ship["constants"];
              for (const auto& constant : constants) settings.constants[constant.first.as<std::string>()] = constant.second.as<int>();
              return module.SetShip(settings);
          },
          "set_mine_model", &SubmarineModule::SetMineModel,
          "end_view", &SubmarineModule::EndView,
          "get_health", &SubmarineModule::GetHealth,
          "get_launcher", &SubmarineModule::GetLauncher,
          "is_mission_complete", &SubmarineModule::IsMissionComplete,
          "get_targets", &SubmarineModule::GetTargets,
          "get_targets_down", &SubmarineModule::GetTargetsDown,
          "get_score", &SubmarineModule::GetScore,
          "finish", &SubmarineModule::Finish,
          "set_held", &SubmarineModule::SetHeld,
          "get_gear", &SubmarineModule::GetGear,
          "get_speed", &SubmarineModule::GetSpeed,
          "get_depth", &SubmarineModule::GetDepth,
          "is_blocked", &SubmarineModule::IsBlocked,
          "get_warnings", &SubmarineModule::GetWarnings,
          "get_alarm_volume", &SubmarineModule::GetAlarmVolume,
          "get_lock_screen", &SubmarineModule::GetLockScreen,
          "get_yaw", &SubmarineModule::GetYaw,
          "get_pitch", &SubmarineModule::GetPitch,
          "get_ticks", &SubmarineModule::GetTicks,
          "set_paused", &SubmarineModule::SetPaused,
          "start", &SubmarineModule::Start,
          "stop", &SubmarineModule::Stop,
          "is_finished", &SubmarineModule::IsFinished
        );
        lua["submarine_module"] = SubmarineModule::getSingletonPtr();
        lua.new_usertype<ChocoboModule>(
          "chocobo_module_type",
          "clear", &ChocoboModule::Clear,
          "add_guide", [](ChocoboModule& module, const int track, const sol::table& data){
              const auto point = [](const sol::table& table){
                  return std::array<int, 3>{table[1].get<int>(), table[2].get<int>(), table[3].get<int>()};
              };
              ChocoboRace::Guide guide;
              guide.left = point(data["left"]);
              guide.right = point(data["right"]);
              guide.event = data.get_or("event", 0);
              guide.terrain_mask = data.get_or("terrain", 0);
              const sol::optional<sol::table> lane = data["lane"];
              const sol::optional<sol::table> speed = data["speed"];
              for (int i = 0; i < 4; ++ i){
                  guide.lane[i] = lane ? static_cast<uint8_t>(lane.value()[i + 1].get<int>()) : 128;
                  guide.speed_change[i] = speed ? static_cast<int8_t>(speed.value()[i + 1].get<int>()) : 0;
              }
              module.AddGuide(track, guide);
          },
          "add_scenery", [](ChocoboModule& module, const int track, const sol::table& data){
              module.AddScenery(
                track, {data[1].get<int>(), data[2].get<int>(), data[3].get<int>()}, data[4].get<int>(),
                data[5].get<int>(), data[6].get<std::string>()
              );
          },
          "set_sprint_guide", &ChocoboModule::SetSprintGuide,
          "set_camera_fov", &ChocoboModule::SetCameraFov,
          "set_chase_camera", &ChocoboModule::SetChaseCamera,
          "add_class", [](ChocoboModule& module, const sol::table& data){
              ChocoboRace::ClassStats stats;
              stats.dash_base = data["dash"][1];
              stats.dash_range = data["dash"][2];
              stats.run_base = data["run"][1];
              stats.run_range = data["run"][2];
              module.AddClass(stats);
          },
          "start_race", [](
            ChocoboModule& module, const int track, const sol::table& data, const int race_class, const int seed,
            const sol::table& models
          ){
              ChocoboRace::PlayerStats player;
              player.dash_speed = data.get_or("dash", player.dash_speed);
              player.run_speed = data.get_or("run", player.run_speed);
              player.response = data.get_or("response", player.response);
              player.handling = data.get_or("handling", player.handling);
              player.cunning = data.get_or("cunning", player.cunning);
              player.type = data.get_or("type", player.type);
              player.terrain = data.get_or("terrain", player.terrain);
              player.colour = data.get_or("colour", player.colour);
              player.stamina = data.get_or("stamina", player.stamina);
              ChocoboModule::RacerModels racers;
              racers.chocobo = models.get_or<std::string>("chocobo", "");
              racers.player_rider = models.get_or<std::string>("player_rider", "");
              racers.opponent_rider = models.get_or<std::string>("opponent_rider", "");
              racers.scale = models.get_or("scale", 5.0f);
              const sol::optional<sol::table> offset = models["rider_offset"];
              if (offset) racers.rider_offset = Ogre::Vector3(
                offset.value()[1].get<float>(), offset.value()[2].get<float>(), offset.value()[3].get<float>()
              );
              const sol::optional<sol::table> tints = models["tints"];
              if (tints) for (int t = 0; t < 4; ++ t) for (int c = 0; c < 3; ++ c)
                  racers.tints[t][c] = tints.value()[t + 1][c + 1].get_or(0.0f);
              const sol::optional<sol::table> racer_tints = models["racer_tints"];
              if (racer_tints) for (int t = 0; t < 6; ++ t) for (int c = 0; c < 3; ++ c)
                  racers.racer_tints[t][c] = racer_tints.value()[t + 1][c + 1].get_or(0.0f);
              const sol::optional<sol::table> player_tints = models["player_tints"];
              if (player_tints) for (int t = 0; t < 5; ++ t) for (int c = 0; c < 3; ++ c)
                  racers.player_tints[t][c] = player_tints.value()[t + 1][c + 1].get_or(0.0f);
              for (int k = 0; k < 3; ++ k){
                  const sol::optional<sol::table> names = models["animations"][k + 1];
                  if (!names) continue;
                  for (size_t i = 1; i <= names.value().size(); ++ i)
                      racers.animations[k].push_back(names.value()[i].get<std::string>());
              }
              return module.StartRace(track, player, race_class, seed, racers, data.get_or("spectator", false));
          },
          "preview", [](ChocoboModule& module, const sol::table& names, const std::string& animation){
              std::vector<std::string> list;
              for (size_t i = 1; i <= names.size(); ++ i) list.push_back(names[i].get<std::string>());
              return module.Preview(list, animation);
          },
          "show_racer", &ChocoboModule::ShowRacer,
          "hide_racer", &ChocoboModule::HideRacer,
          "set_frozen", &ChocoboModule::SetFrozen,
          "get_top_two", [](const ChocoboModule& module, sol::this_state state){
              int first = 0;
              int second = 0;
              sol::state_view lua(state);
              if (!module.GetTopTwo(first, second)) return sol::table(lua.create_table());
              return sol::table(lua.create_table_with(1, first, 2, second));
          },
          // The racers for the interface, from 0 (the player): their place now (from 1), the place they finished in
          // (0 before), where they are on the track, the stamina, if they are tired and their type.
          "get_racers", [](const ChocoboModule& module, sol::this_state state){
              sol::state_view lua(state);
              sol::table racers = lua.create_table();
              const ChocoboRace* race = module.GetRace();
              if (race == nullptr) return racers;
              const auto ranks = race->Ranks();
              for (int i = 0; i < ChocoboRace::RACERS; ++ i){
                  const ChocoboRace::Racer& racer = race->GetRacer(i);
                  racers[i + 1] = lua.create_table_with(
                    "rank", ranks[i], "finished", race->Place(i), "x", racer.position[0], "z", racer.position[2],
                    "stamina", racer.stamina, "max_stamina", racer.max_stamina, "dash", racer.dash_speed, "tired", racer.tired,
                    "type", racer.type, "colour", racer.colour, "body", racer.body
                  );
              }
              return racers;
          },
          "get_clock", &ChocoboModule::GetClock,
          "get_place", &ChocoboModule::GetPlayerPlace,
          "get_rank", &ChocoboModule::GetPlayerRank,
          "get_bumps", &ChocoboModule::GetBumps,
          "get_player_bumps", &ChocoboModule::GetPlayerBumps,
          "get_player_lateral", &ChocoboModule::GetPlayerLateral,
          "get_player_depth", &ChocoboModule::GetPlayerDepth,
          "is_player_finished", &ChocoboModule::IsPlayerFinished,
          "get_time", &ChocoboModule::GetRaceTime,
          "get_stamina", &ChocoboModule::GetPlayerStamina,
          "start", &ChocoboModule::Start,
          "stop", &ChocoboModule::Stop,
          "is_running", &ChocoboModule::IsRunning
        );
        lua["chocobo_module"] = ChocoboModule::getSingletonPtr();
    }
}
