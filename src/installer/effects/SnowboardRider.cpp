/*
 * V-Gears
 * Copyright (C) 2022 V-Gears Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <cmath>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include "installer/effects/SnowboardRider.h"
#include "installer/effects/X86Machine.h"

namespace SnowboardRider{

    namespace{

        /**
         * The code that is run: the constructor of a rider (thiscall, the number of the rider), the start of a
         * change of pose (thiscall: pose, frames and curve), the advance of the change (thiscall, the speed as a
         * float) and the placement of the parts (thiscall, the matrix of the rider).
         */
        const uint32_t CREATE = 0x72669b;
        const uint32_t START_POSE = 0x726c07;
        const uint32_t ADVANCE_POSE = 0x726caf;
        const uint32_t PLACE = 0x72706e;

        /**
         * Functions replaced: the allocation of memory, the drawing of a part (thiscall: its matrix, its model,
         * flags and 0) and the end of the drawing (thiscall).
         */
        const uint32_t ALLOCATE = 0x65e6f0;
        const uint32_t DRAW_PART = 0x728319;
        const uint32_t DRAW_PART_ARGUMENTS = 4 * 4;
        const uint32_t END_DRAWING = 0x728f7b;

        /**
         * Operands with the size of a rider (in 0x719120), the number of poses (in 0x72656d), the list with the
         * poses of each rider, which ends with 0 (in 0x72656d), and the list of the parts of each rider (in
         * 0x72669b).
         */
        const uint32_t RIDER_SIZE = 0x71946e;
        const uint32_t POSE_COUNT = 0x72659e;
        const uint32_t POSE_LISTS = 0x7265e0;
        const uint32_t PART_LISTS = 0x726934;

        const uint32_t MAX_RIDERS = 8;
        const uint32_t MAX_POSES = 1024;
        const uint32_t MAX_PARTS = 64;
        /** Memory given to the code to allocate. */
        const uint32_t HEAP = X86Machine::SCRATCH + 0x1000;
        const uint32_t HEAP_END = X86Machine::SCRATCH + X86Machine::SCRATCH_SIZE;

        uint32_t FloatBits(const float value){
            uint32_t bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        /** Runs the code of one rider. */
        class Recorder{

            public:

                Recorder(const ExeImage& exe, const uint32_t number): machine_(exe){
                    machine_.Replace(ALLOCATE, [this](){
                        const uint32_t size = (machine_.GetArgument(0) + 15u) & ~15u;
                        if (heap_ + size > HEAP_END) throw std::runtime_error("The snowboard riders need too much memory");
                        const uint32_t address = heap_;
                        heap_ += size;
                        return address;
                    });
                    machine_.Replace(DRAW_PART, [this](){
                        const int object = static_cast<int>(machine_.GetArgument(1));
                        // ff7.exe draws nothing for the parts without a model.
                        if (object < 0) return 0u;
                        const uint32_t matrix = machine_.GetArgument(0);
                        Placement placement;
                        for (uint32_t row = 0; row < 3; ++ row){
                            for (uint32_t column = 0; column < 3; ++ column)
                                placement.rotation[row * 3 + column] = machine_.ReadFloat(matrix + (row * 4 + column) * 4);
                            placement.position[row] = machine_.ReadFloat(matrix + (12 + row) * 4);
                        }
                        drawn_.push_back({{object, static_cast<int>(machine_.GetArgument(2))}, placement});
                        return 0u;
                    }, DRAW_PART_ARGUMENTS);
                    machine_.Replace(END_DRAWING, [](){return 0u;});
                    // The rider, and the matrix of its place in the world, which is none.
                    rider_ = heap_;
                    heap_ += (exe.ReadDword(RIDER_SIZE) & 0xFF) + 16u;
                    world_ = heap_;
                    heap_ += 64;
                    for (uint32_t i = 0; i < 4; ++ i) machine_.WriteFloat(world_ + i * 20, 1);
                    machine_.SetRegister(1, rider_);
                    machine_.Call(CREATE, {number});
                }

                /** Places the parts in a pose. */
                std::vector<std::pair<Part, Placement>> Pose(const uint32_t pose){
                    // A change of pose of one frame, finished at once.
                    machine_.SetRegister(1, rider_);
                    machine_.Call(START_POSE, {pose, 1, 0});
                    machine_.SetRegister(1, rider_);
                    machine_.Call(ADVANCE_POSE, {FloatBits(1)});
                    drawn_.clear();
                    machine_.SetRegister(1, rider_);
                    machine_.Call(PLACE, {world_});
                    return drawn_;
                }

            private:

                X86Machine machine_;
                uint32_t heap_ = HEAP;
                uint32_t rider_ = 0;
                uint32_t world_ = 0;
                std::vector<std::pair<Part, Placement>> drawn_;
        };

        void WriteNumber(std::ostringstream& out, const float value){
            // Four decimals are much less than a pixel; -0 is written as 0.
            const float rounded = std::round(value * 10000.0f) / 10000.0f;
            out << (rounded == 0 ? 0.0f : rounded);
        }
    }

    std::vector<Rider> Read(const ExeImage& exe){
        const uint32_t poses = exe.ReadDword(POSE_COUNT);
        if (poses == 0 || poses > MAX_POSES) throw std::runtime_error("ff7.exe doesn't have the poses of the snowboard riders");
        const uint32_t pose_lists = exe.ReadDword(POSE_LISTS);
        std::vector<Rider> riders;
        for (uint32_t number = 0; number < MAX_RIDERS && exe.ReadDword(pose_lists + number * 4) != 0; ++ number){
            if (exe.ReadDword(exe.ReadDword(PART_LISTS) + number * 4) == 0)
                throw std::runtime_error("ff7.exe doesn't have the parts of a snowboard rider");
            Recorder recorder(exe, number);
            Rider rider;
            for (uint32_t pose = 0; pose < poses; ++ pose){
                const std::vector<std::pair<Part, Placement>> drawn = recorder.Pose(pose);
                if (drawn.empty() || drawn.size() > MAX_PARTS)
                    throw std::runtime_error("ff7.exe doesn't place the parts of a snowboard rider as expected");
                std::vector<Placement> placements;
                for (size_t i = 0; i < drawn.size(); ++ i){
                    if (pose == 0) rider.parts.push_back(drawn[i].first);
                    else if (
                      drawn.size() != rider.parts.size() || drawn[i].first.object != rider.parts[i].object
                    ) throw std::runtime_error("ff7.exe doesn't place the parts of a snowboard rider as expected");
                    placements.push_back(drawn[i].second);
                }
                rider.poses.push_back(placements);
            }
            riders.push_back(rider);
        }
        if (riders.empty()) throw std::runtime_error("ff7.exe doesn't have the snowboard riders");
        return riders;
    }

    std::string ToLua(const std::vector<Rider>& riders){
        std::ostringstream out;
        out << "-- The riders of the snowboard minigame, posed by ff7.exe. Each part is a model of the TMD file; in each\n"
          "-- pose, a point p of it is at p * rotation + position, with p as a row (units of the PlayStation, y\n"
          "-- down). Each pose has, for each part, the rotation by rows and then the position.\n"
          "SnowboardRiders = {\n";
        for (const Rider& rider : riders){
            out << "    {\n        parts = {";
            for (size_t i = 0; i < rider.parts.size(); ++ i){
                out << (i > 0 ? ", " : "") << "{object = " << rider.parts[i].object << ", flags = "
                  << rider.parts[i].flags << "}";
            }
            out << "},\n        poses = {\n";
            for (const std::vector<Placement>& pose : rider.poses){
                out << "            {";
                bool first = true;
                for (const Placement& placement : pose){
                    for (const float value : placement.rotation){
                        out << (first ? "" : ", ");
                        WriteNumber(out, value);
                        first = false;
                    }
                    for (const float value : placement.position){
                        out << ", ";
                        WriteNumber(out, value);
                    }
                }
                out << "},\n";
            }
            out << "        },\n    },\n";
        }
        out << "}\n";
        return out.str();
    }
}
