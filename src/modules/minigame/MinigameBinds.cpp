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
#include "modules/minigame/SnowboardModule.h"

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
            tables.script_buttons = Numbers(ride["script_buttons"]);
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
          "set_track_ride", [](SnowboardModule& module, const int track, const sol::table& flags, const bool closed){
              return module.SetTrackRide(track, Numbers(flags), closed);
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
          "is_finished", &SnowboardModule::IsFinished
        );
        lua["snowboard_module"] = SnowboardModule::getSingletonPtr();
    }
}
