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

#include <algorithm>
#include <cmath>
#include "modules/minigame/SnowboardRide.h"

namespace VGears{

    namespace{

        /** Units of a turn. */
        const int TURN = 4096;
        const int HALF_TURN = TURN / 2;
        const int QUARTER_TURN = TURN / 4;
        const int ANGLE_MASK = TURN - 1;
        const float PI = static_cast<float>(M_PI);
        const float TWO_PI = 2 * PI;
        /** Radians per unit of a turn, and units per radian. */
        const float RADIANS = TWO_PI / TURN;
        const float UNITS = TURN / TWO_PI;
        /** Fixed point of the integer matrices of the PlayStation. */
        const int ONE = 4096;
        const int SIDE = SnowboardCourse::SIDE;
        const int TRIANGLES = (SIDE - 1) * (SIDE - 1) * 2;
        /** The point of a block whose row starts the last row, and the one that ends it. */
        const int LAST_ROW = SnowboardCourse::POINTS - SIDE;
        const int LAST_POINT = SnowboardCourse::POINTS - 1;
        /** Points per row of cells of a block (two triangles per cell). */
        const int ROW_TRIANGLES = (SIDE - 1);
        /** The measures of a block: the x edges, the z edges, the search radius, and the first angle of the edges. */
        const int X_EDGES = 0;
        const int Z_EDGES = 3;
        const int EDGES = 3;
        const int SEARCH = 6;
        const int EDGE_ANGLES = 8;
        /** Regions of a block (4 by 4) per kind of block. */
        const int REGIONS = 16;
        /** Codes of the tracking: in, an edge, the end of the course, and closed tracks. */
        const int TRACK_IN = 0;
        const int TRACK_EDGE = 1;
        const int TRACK_END = 2;
        const int TRACK_CLOSED_1 = 3;
        const int TRACK_CLOSED_2 = 4;
        /** What the tracking does in each region. */
        enum Region{
            IN, NEXT, PREVIOUS, FORK, TAKE_1, TAKE_2, FORK_1, FORK_2, EDGE
        };
        /** Placement flags. */
        const int BLOCK_BIG_JUMP = 0x1;
        const int BLOCK_CAMERA = 0x8;
        const int BLOCK_SNAP = 0x20;
        const int BLOCK_GOAL = 0x80;
        /** Script operations. */
        enum Operation{
            OP_END, OP_POSE, OP_LOOP, OP_LOOP_END, OP_GOTO, OP_ON_EVENT, OP_YIELD, OP_STATE, OP_JUMP,
            OP_WAIT_BUTTON, OP_BRANCH, OP_CLEAR_EVENT, OP_PUSH, OP_NOTHING, OPERATIONS
        };
        const int EVENTS = 4;
        const int LOOPS = 3;
        /** Events: landing, and the end of a fall. */
        const int EVENT_LANDING = 0;
        const int EVENT_FALLEN = 1;
        /** States the code names. */
        enum State{
            RIDING = 1, PUSHING = 2, JUMP = 3, JUMP_RIGHT = 4, JUMP_LEFT = 5, BIG_JUMP = 6, SIDE_HIT = 8,
            SIDE_HIT_OTHER = 9, TURN_LEFT = 17, TURN_RIGHT = 18, BRAKING = 22, FALL_LEFT = 23
        };
        /** Bounce codes of the table: nothing, and slowing down. */
        const int BOUNCE_NOTHING = 0xff;
        const int BOUNCE_SLOW = 0xfe;
        /** The poses of a rider the code of the states uses. */
        const int POSE_TURN_START = 0;
        const int POSE_BRAKE = 1;
        const int POSE_TURN_LEFT = 2;
        const int POSE_TURN_RIGHT = 3;
        const int POSE_STAND = 4;
        /** The kinds of camera turns. */
        const int CAMERA_KEEP = 0;
        const int CAMERA_VELOCITY = 1;

        int Trunc(const float value){return static_cast<int>(value);}

        int Shift(const float shift){return static_cast<int>(shift);}

        /** atan2 in units of a turn, as ff7.exe rounds it. */
        int Ratan2(const int y, const int x){
            return Trunc(std::atan2(static_cast<float>(y), static_cast<float>(x)) * 180.0f / PI * (TURN / 360.0f));
        }

        int Rsin(const int angle){return Trunc(std::sin(angle * (360.0f / TURN) * PI / 180.0f) * ONE);}

        /** The integer matrix ff7.exe turns points around the vertical with (as columns: M v). */
        struct IntTurn{
            int c = ONE;
            int s = 0;
        };

        IntTurn TurnY(const int angle){
            IntTurn turn;
            const float radians = angle * PI / HALF_TURN;
            turn.s = Trunc(std::sin(radians) * ONE);
            turn.c = Trunc(std::cos(radians) * ONE);
            return turn;
        }

        int Clamp16(const int value){return std::max(-32768, std::min(32767, value));}

        int ToShort(const int value){return static_cast<int16_t>(static_cast<uint16_t>(value & 0xffff));}

        /** Turns x and z by an integer matrix, as 0x65eb5b does. */
        void TurnXZ(const IntTurn& turn, const int x, const int z, int& out_x, int& out_z){
            out_x = Clamp16((turn.c * x + turn.s * z) / ONE);
            out_z = Clamp16((- turn.s * x + turn.c * z) / ONE);
        }

        float Normalise(float angle){
            angle = std::fmod(angle, TWO_PI);
            if (angle < 0) angle += TWO_PI;
            return angle;
        }

        /** Goes from an angle towards another by at most a step, the short way (0x72284a). */
        float Approach(const float target, const float current, float step){
            float difference = Normalise(target) - Normalise(current);
            if (difference < 0) difference += TWO_PI;
            if (difference < PI){
                if (difference > step) difference = step;
            }
            else{
                difference = difference - TWO_PI;
                step = - step;
                if (difference < step) difference = step;
            }
            return Normalise(current + difference);
        }

        /** The easings of the poses. */
        float Ease(const int easing, const float t){
            switch (easing){
                case 1: return (std::sin((t - 0.5f) * PI) + 1) * 0.5f;
                case 2: return 1 - std::sin((t + 1) * 0.5f * PI);
                case 3: return - std::sin((t + 2) * PI * 0.5f);
                default: return t;
            }
        }

        /** The turn matrix of 0x65f32b, by rows, for angles x, y and z. */
        Ogre::Matrix3 TiltMatrix(const float x, const float y, const float z){
            const float sx = std::sin(x), cx = std::cos(x);
            const float sy = std::sin(y), cy = std::cos(y);
            const float sz = std::sin(z), cz = std::cos(z);
            return Ogre::Matrix3(
              cy * cz + sx * sy * sz, - cy * sz + cz * sx * sy, cx * sy,
              cx * sz, cx * cz, - sx,
              - cz * sy + cy * sx * sz, sy * sz + cy * sx * cz, cx * cy
            );
        }

        /** The turn matrix of 0x65f457, by rows. */
        Ogre::Matrix3 ViewMatrix(const float x, const float y, const float z){
            const float sx = std::sin(x), cx = std::cos(x);
            const float sy = std::sin(y), cy = std::cos(y);
            const float sz = std::sin(z), cz = std::cos(z);
            return Ogre::Matrix3(
              cy * cz, - cy * sz, sy,
              cx * sz + sx * sy * cz, cx * cz - sx * sy * sz, - sx * cy,
              sx * sz - cx * sy * cz, cz * sx + cx * sy * sz, cx * cy
            );
        }

        /** A row times a matrix. */
        Ogre::Vector3 RowTimes(const Ogre::Vector3& row, const Ogre::Matrix3& matrix){
            return matrix.Transpose() * row;
        }
    }

    const int SnowboardRide::FRAME_RATE;

    bool SnowboardRide::Constants::Set(const std::string& name, const float value){
#define VGEARS_SNOWBOARD_CONSTANT_SET(member) \
        if (name == #member){ \
            member = value; \
            if (std::find(set_.begin(), set_.end(), name) == set_.end()) set_.push_back(name); \
            return true; \
        }
        VGEARS_SNOWBOARD_CONSTANTS(VGEARS_SNOWBOARD_CONSTANT_SET)
#undef VGEARS_SNOWBOARD_CONSTANT_SET
        return false;
    }

    const std::vector<std::string>& SnowboardRide::Constants::Names(){
#define VGEARS_SNOWBOARD_CONSTANT_NAME(member) #member,
        static const std::vector<std::string> names = {VGEARS_SNOWBOARD_CONSTANTS(VGEARS_SNOWBOARD_CONSTANT_NAME)};
#undef VGEARS_SNOWBOARD_CONSTANT_NAME
        return names;
    }

    bool SnowboardRide::SetUp(
      const SnowboardCourse& course, const Tables& tables, const Constants& constants, const Rider& rider,
      const bool story
    ){
        ready_ = false;
        if (!course.CanRide() || !constants.IsComplete()) return false;
        const size_t states = tables.camera_modes.size();
        if (states == 0 || tables.regions.empty() || tables.script_buttons.empty()) return false;
        if (tables.bounces.size() < states * static_cast<size_t>(constants.bounce_stride)) return false;
        if (rider.poses.empty() || rider.scripts.size() < states) return false;
        const size_t parts = rider.poses[0].size();
        for (const std::vector<Placement>& pose : rider.poses) if (pose.size() != parts) return false;
        for (const int pose : rider.state_poses)
            if (pose < 0 || pose >= static_cast<int>(rider.poses.size())) return false;
        course_ = &course;
        tables_ = tables;
        constants_ = constants;
        rider_ = rider;
        story_ = story;
        ready_ = true;
        return true;
    }

    const SnowboardCourse::Placement& SnowboardRide::PlacementAt(const int track, const int block) const{
        return course_->GetTracks()[track].placements[block];
    }

    const SnowboardCourse::Block& SnowboardRide::BlockAt(const int track, const int block) const{
        return course_->GetBlocks()[PlacementAt(track, block).block];
    }

    int SnowboardRide::BlockFlags(const int track, const int block) const{
        return course_->GetTracks()[track].flags[block];
    }

    void SnowboardRide::Start(const unsigned int seed){
        if (!ready_) return;
        random_.seed(seed);
        sounds_.clear();
        finished_ = false;
        track_end_ = false;
        end_started_ = false;
        end_grey_ = false;
        end_frames_ = 0;
        end_fade_ = 0;
        goal_ = false;
        stopped_ = false;
        held_ = 0;
        pressed_ = 0;
        hits_ = 0;
        step_count_ = 0;
        accel_shift_ = 0;
        // 0x71c1d5 clears the boost of the balloons.
        boost_ = false;
        // 0x71c1d5 (track 0, block 0, the start state).
        track_ = 0;
        block_ = 0;
        const SnowboardCourse::Block& block = BlockAt(track_, block_);
        const SnowboardCourse::Placement& placement = PlacementAt(track_, block_);
        // 0x71c2ed: the camera begins as it is when the fly-in ends.
        camera_pitch_ = constants_.camera_pitch_offset * RADIANS;
        camera_yaw_ = constants_.camera_start_yaw;
        intro_ = 0;
        // The middle of the block, turned the other way around (as ff7.exe does), from its first point.
        const int middle_x = (block.measures[X_EDGES] + block.measures[X_EDGES + 2]) >> 1;
        const int middle_y = static_cast<int>(block.points[3].y + block.points[LAST_ROW + 3].y) >> 1;
        const int middle_z = (block.measures[Z_EDGES] + block.measures[Z_EDGES + 2]) >> 1;
        int x = 0, z = 0;
        TurnXZ(TurnY(- placement.yaw), middle_x, middle_z, x, z);
        position_ = Ogre::Vector3(
          (static_cast<int>(placement.position.x) + x) * UNIT, (static_cast<int>(placement.position.y) + middle_y) * UNIT,
          (static_cast<int>(placement.position.z) + z) * UNIT
        );
        previous_ = position_;
        step_start_ = position_;
        step_start_track_ = track_;
        step_start_block_ = block_;
        velocity_ = Ogre::Vector3::ZERO;
        fall_ = 0;
        heading_ = placement.yaw * RADIANS;
        tilt_x_ = tilt_z_ = tilt_target_x_ = tilt_target_z_ = 0;
        lean_ = 0;
        normal_ = Ogre::Vector3::ZERO;
        state_ = static_cast<int>(constants_.start_state);
        entered_ = false;
        frames_ = 0;
        speed_ = 0;
        air_ = 0;
        ground_ = position_.y;
        turn_ = turn_count_ = wobble_ = spin_ = fall_time_ = 0;
        frozen_ = false;
        int ground = 0;
        local_x_ = x;
        local_z_ = z;
        cell_ = FindCell(block, Trunc(position_.x) >> 12, Trunc(position_.z) >> 12, ground);
        ground_flags_ = ground;
        step_start_cell_ = cell_;
        // 0x72066d.
        pose_left_ = 0;
        const std::vector<Placement>& first = rider_.poses[rider_.state_poses[POSE_STAND]];
        pose_.assign(first.size(), PartPose());
        for (size_t part = 0; part < first.size(); ++ part){
            pose_[part].turn = Ogre::Quaternion(first[part].rotation.Transpose());
            pose_[part].position = first[part].position;
        }
        pose_start_ = pose_;
        pose_target_ = pose_;
        track_heading_ = 0;
        block_yaw_ = 0;
        curve_ = 0;
        ResetScript();
        UpdateCurve();
        UpdateCameraTarget();
    }

    void SnowboardRide::Step(const uint16_t buttons){
        if (!ready_ || finished_) return;
        if (end_grey_){
            // 0x71aa0b: the rider stays where it is while the picture goes from white to black.
            end_fade_ -= static_cast<int>(constants_.end_fade_out);
            if (end_fade_ <= 0){
                end_fade_ = 0;
                finished_ = true;
            }
            return;
        }
        if (!story_ && goal_ && !stopped_) Coast();
        // After the goal, the buttons do nothing.
        uint16_t taken = goal_ ? 0 : buttons;
        if (end_started_){
            // 0x71a924: the force that lifts the rider off the end of the course, and the jump button held while
            // it jumps.
            velocity_.y -= constants_.end_lift;
            taken = (state_ >= JUMP && state_ <= BIG_JUMP) ? CROSS : 0;
        }
        pressed_ = end_started_ ? 0 : taken & ~held_;
        held_ = taken;
        // The frame that reaches the goal is a frame of the race; the ones after it are the frames of the end.
        const bool after_goal = goal_;
        ++ step_count_;
        if (intro_ < constants_.intro_length) ++ intro_;
        // 0x71a426: the position at the start of the frame is kept for the bounces and the objects.
        previous_ = position_;
        step_start_ = position_;
        step_start_track_ = track_;
        step_start_block_ = block_;
        step_start_cell_ = cell_;
        PlayerUpdate();
        SmoothTilt();
        RunState();
        // After the goal the buttons do nothing. In the story the rider goes on down the course (0x71a855) and
        // goes off the end of it; in the Gold Saucer it stops (0x71a426).
        if (BlockFlags(track_, block_) & BLOCK_GOAL) goal_ = true;
        if (story_ && after_goal) StepEnd();
        if (!story_ && goal_ && state_ == static_cast<int>(constants_.goal_stop_state)) stopped_ = true;
    }

    void SnowboardRide::StepEnd(){
        if (end_started_){
            // 0x71a924: after some frames, the picture goes white by steps, and then it goes to black.
            ++ end_frames_;
            if (end_frames_ > static_cast<int>(constants_.end_wait)){
                end_fade_ += static_cast<int>(constants_.end_fade_in);
                if (end_fade_ >= static_cast<int>(constants_.end_fade_limit)) end_grey_ = true;
            }
            return;
        }
        // 0x71a855: in the last rows of the last block, the rider jumps.
        const int last = static_cast<int>(course_->GetTracks()[track_].placements.size()) - 1;
        if (block_ == last && cell_ >= static_cast<int>(constants_.end_jump_cell)){
            if (state_ == 1 || (state_ > 0x10 && state_ <= 0x12)) SetState(static_cast<int>(constants_.end_jump_state));
        }
        if (track_end_){
            end_started_ = true;
            end_frames_ = 0;
            end_fade_ = 0;
        }
    }

    void SnowboardRide::Coast(){
        // 0x71adcf: the states of riding turn into the one that coasts and turns around, and the standing ones
        // into the one that stops; the rider has stopped when it is in that one.
        const int goal = state_ >= 0 && state_ < static_cast<int>(tables_.goal_states.size())
          ? tables_.goal_states[state_] : -1;
        if (goal == 0) SetState(static_cast<int>(constants_.goal_coast_state));
        else if (goal == 1) SetState(static_cast<int>(constants_.goal_stop_state));
    }

    void SnowboardRide::TurnAround(){
        // 0x722280, only in the Gold Saucer: the rider slows down and turns, faster and faster, until it faces up
        // the slope; then it stops and its script goes on.
        if (branch_ == 0){
            velocity_.x -= velocity_.x * constants_.turnaround_slow;
            velocity_.z -= velocity_.z * constants_.turnaround_slow;
            if (frames_ < constants_.turnaround_max) frames_ += static_cast<int>(constants_.turnaround_step);
            heading_ -= frames_ * RADIANS;
            const int facing = Trunc(heading_ * UNITS);
            const int away = (std::abs(facing - track_heading_) + static_cast<int>(constants_.turnaround_back)) & ANGLE_MASK;
            if (away < constants_.turnaround_window){
                branch_ = 1;
                velocity_.x = 0;
                velocity_.z = 0;
                fired_[EVENT_LANDING] = true;
            }
        }
        RunScript();
    }

    void SnowboardRide::HitObject(const int state, const float keep){
        // 0x71b966 puts the rider back, with its block and triangle (and here its track too, which ff7.exe
        // leaves, so that the block is always one of the track).
        position_ = step_start_;
        track_ = step_start_track_;
        block_ = step_start_block_;
        cell_ = step_start_cell_;
        velocity_.x *= keep;
        velocity_.z *= keep;
        if (state >= 0) SetState(state);
    }

    std::array<int, 3> SnowboardRide::GetUnits() const{
        return {Trunc(position_.x) >> 12, Trunc(position_.y) >> 12, Trunc(position_.z) >> 12};
    }

    void SnowboardRide::SetState(const int state){
        state_ = state;
        entered_ = false;
    }

    void SnowboardRide::PlayerUpdate(){
        // 0x71ef63.
        UpdateNormal();
        MoveHorizontally();
        Track();
        UpdateCurve();
        UpdateCameraTarget();
        UpdateCamera();
        UpdateGround();
        MoveVertically();
        UpdateTiltTargets();
    }

    void SnowboardRide::UpdateNormal(){
        // 0x71e913: the normal of the triangle under the rider, turned with the block.
        if (cell_ < 0) return;
        const SnowboardCourse::Block& block = BlockAt(track_, block_);
        const int* triangle = &block.triangles[cell_ * 3];
        const Ogre::Vector3& a = block.points[triangle[0]];
        const Ogre::Vector3& b = block.points[triangle[1]];
        const Ogre::Vector3& c = block.points[triangle[2]];
        const int x1 = static_cast<int>(b.x - a.x), y1 = static_cast<int>(b.y - a.y), z1 = static_cast<int>(b.z - a.z);
        const int x2 = static_cast<int>(c.x - b.x), y2 = static_cast<int>(c.y - b.y), z2 = static_cast<int>(c.z - b.z);
        const int nx = ToShort(- (y1 * z2 - z1 * y2) >> 3);
        const int ny = ToShort((z1 * x2 - x1 * z2) >> 3);
        const int nz = ToShort(- (x1 * y2 - y1 * x2) >> 3);
        const IntTurn turn = TurnY(PlacementAt(track_, block_).yaw);
        int out_x = 0, out_z = 0;
        TurnXZ(turn, nx, nz, out_x, out_z);
        normal_ = Ogre::Vector3(static_cast<float>(out_x), static_cast<float>(ny), static_cast<float>(out_z));
    }

    void SnowboardRide::MoveHorizontally(){
        // 0x7223fd.
        if (!frozen_){
            if (air_ < 1){
                const float scale = 1.0f / static_cast<float>(1 << accel_shift_);
                const float slowing = 1.0f - speed_ / constants_.slope_speed;
                float ax = normal_.x * scale;
                float az = normal_.z * scale;
                // Pulling the way the rider goes pulls less the faster it goes.
                if ((ax >= 0) == (velocity_.x >= 0)) ax *= slowing;
                if ((az >= 0) == (velocity_.z >= 0)) az *= slowing;
                if (!story_ && boost_){
                    ax *= constants_.gold_saucer_slope_boost;
                    az *= constants_.gold_saucer_slope_boost;
                }
                velocity_.x += ax;
                velocity_.z += az;
                const bool jumping = state_ >= JUMP && state_ <= BIG_JUMP;
                if (!jumping && (ground_flags_ & static_cast<int>(constants_.ramp_cell))){
                    const int shift = Shift(constants_.ramp_shift);
                    velocity_.y = static_cast<float>((speed_ << shift) / (1 << shift));
                    fall_ = 0;
                }
            }
            else{
                const int shift = std::max(
                  Shift(constants_.air_drag_min), Shift(constants_.air_drag_base) - (air_ >> Shift(constants_.air_drag_shift))
                );
                const float drag = 1.0f / static_cast<float>(1 << shift);
                velocity_.x -= velocity_.x * drag;
                velocity_.z -= velocity_.z * drag;
            }
            position_.x += velocity_.x;
            position_.z += velocity_.z;
        }
        const float x = velocity_.x * constants_.speed_scale;
        const float z = velocity_.z * constants_.speed_scale;
        speed_ = Trunc(std::sqrt(x * x + z * z));
    }

    void SnowboardRide::Local(Tracking& tracking) const{
        // 0x71da30: the position in the frame of the block.
        const SnowboardCourse::Placement& placement = PlacementAt(tracking.track, tracking.block);
        const int x = ToShort(tracking.x - static_cast<int>(placement.position.x));
        const int z = ToShort(tracking.z - static_cast<int>(placement.position.z));
        TurnXZ(TurnY(- placement.yaw), x, z, tracking.local_x, tracking.local_z);
    }

    int SnowboardRide::FindCell(const SnowboardCourse::Block& block, const int x, const int z, int& ground) const{
        // 0x71dade: the triangle under a point, looked for from the last one.
        const int radius = block.measures[SEARCH];
        for (int cell = TRIANGLES - 1; cell >= 0; -- cell){
            const int* triangle = &block.triangles[cell * 3];
            bool near = true;
            for (int corner = 0; corner < 3 && near; ++ corner){
                const Ogre::Vector3& point = block.points[triangle[corner]];
                near = std::abs(static_cast<int>(point.x) - x) <= radius && std::abs(static_cast<int>(point.z) - z) <= radius;
            }
            if (!near) continue;
            const Ogre::Vector3& a = block.points[triangle[0]];
            const Ogre::Vector3& b = block.points[triangle[1]];
            const Ogre::Vector3& c = block.points[triangle[2]];
            auto side = [x, z](const Ogre::Vector3& u, const Ogre::Vector3& v){
                const int uz = ToShort(static_cast<int>(u.z) - z), ux = ToShort(static_cast<int>(u.x) - x);
                const int vz = ToShort(static_cast<int>(v.z) - z), vx = ToShort(static_cast<int>(v.x) - x);
                return uz * vx - vz * ux;
            };
            if (side(c, a) < 0 || side(a, b) < 0 || side(b, c) < 0) continue;
            ground = block.ground[cell];
            return cell;
        }
        return -1;
    }

    void SnowboardRide::Accept(const Tracking& tracking, const bool block, const bool track){
        if (track) track_ = tracking.track;
        if (block) block_ = tracking.block;
        cell_ = tracking.cell;
        ground_flags_ = tracking.ground;
    }

    int SnowboardRide::NextBlock(Tracking& tracking){
        // 0x71df1d.
        ++ tracking.block;
        if (tracking.block >= static_cast<int>(course_->GetTracks()[tracking.track].placements.size())){
            if (!story_) return TRACK_END;
            // 0x71df59: the rider goes on, off the end of the course.
            track_end_ = true;
            return TRACK_IN;
        }
        Local(tracking);
        if (tracking.local_z > 0) tracking.local_z = 0;
        tracking.cell = FindCell(BlockAt(tracking.track, tracking.block), tracking.local_x, tracking.local_z, tracking.ground);
        if (tracking.cell < 0) return TRACK_EDGE;
        Accept(tracking, true, false);
        return TRACK_IN;
    }

    int SnowboardRide::EnterTrack(Tracking& tracking){
        // 0x71e235: the first block of another track.
        tracking.block = 0;
        Local(tracking);
        tracking.cell = FindCell(BlockAt(tracking.track, tracking.block), tracking.local_x, tracking.local_z, tracking.ground);
        if (tracking.cell < 0) return TRACK_EDGE;
        Accept(tracking, true, true);
        return TRACK_IN;
    }

    int SnowboardRide::Handle(const int region, Tracking& tracking){
        const SnowboardCourse::Track& track = course_->GetTracks()[tracking.track];
        auto in = [this, &tracking](){
            tracking.cell = FindCell(BlockAt(tracking.track, tracking.block), tracking.local_x, tracking.local_z, tracking.ground);
            return tracking.cell >= 0;
        };
        auto closed = [this, &track](const int next){
            return next >= 0 && course_->GetTracks()[next].closed;
        };
        switch (region){
            case IN:
                if (!in()) return TRACK_EDGE;
                Accept(tracking, false, false);
                return TRACK_IN;
            case NEXT:
                return NextBlock(tracking);
            case PREVIOUS:
                -- tracking.block;
                if (tracking.block < 0){
                    if (track.previous < 0) return TRACK_EDGE;
                    tracking.track = track.previous;
                    tracking.block = static_cast<int>(course_->GetTracks()[tracking.track].placements.size()) - 1;
                    Local(tracking);
                    if (!in()) return TRACK_EDGE;
                    Accept(tracking, true, true);
                    return TRACK_IN;
                }
                Local(tracking);
                if (!in()) return TRACK_EDGE;
                Accept(tracking, true, false);
                return TRACK_IN;
            case FORK:
                if (!in()) return NextBlock(tracking);
                Accept(tracking, false, false);
                return TRACK_IN;
            case TAKE_1:
            case TAKE_2:{
                const int next = track.next[region == TAKE_1 ? 0 : 1];
                if (!story_ && closed(next)) return region == TAKE_1 ? TRACK_CLOSED_1 : TRACK_CLOSED_2;
                tracking.track = next;
                return EnterTrack(tracking);
            }
            case FORK_1:
            case FORK_2:{
                if (in()){
                    Accept(tracking, false, false);
                    return TRACK_IN;
                }
                const int next = track.next[region == FORK_1 ? 0 : 1];
                // ff7.exe looks at the mode only for the first track.
                if ((region == FORK_2 || !story_) && closed(next))
                    return region == FORK_1 ? TRACK_CLOSED_1 : TRACK_CLOSED_2;
                tracking.track = next;
                return EnterTrack(tracking);
            }
            default:
                return TRACK_EDGE;
        }
    }

    void SnowboardRide::Track(){
        // Past the end of the course of the story there is nothing to track (0x71aa69).
        if (track_end_) return;
        // 0x71d7fb: positions are whole numbers of 4096ths, and the rider goes back where it was the frame
        // before when it can't go on.
        Tracking tracking;
        tracking.track = track_;
        tracking.block = block_;
        const int x = Trunc(position_.x), y = Trunc(position_.y), z = Trunc(position_.z);
        const int previous_x = Trunc(previous_.x), previous_y = Trunc(previous_.y), previous_z = Trunc(previous_.z);
        tracking.x = x >> 12;
        tracking.z = z >> 12;
        Local(tracking);
        const SnowboardCourse::Block& block = BlockAt(tracking.track, tracking.block);
        int region_x = 0;
        while (region_x < EDGES && tracking.local_x >= block.measures[X_EDGES + region_x]) ++ region_x;
        int region_z = 0;
        while (region_z < EDGES && tracking.local_z <= block.measures[Z_EDGES + region_z]) ++ region_z;
        const size_t index = static_cast<size_t>(block.header[0] * REGIONS + region_x + region_z * 4);
        const int region = index < tables_.regions.size() ? tables_.regions[index] : EDGE;
        const int code = Handle(region, tracking);
        if (code != TRACK_IN){
            position_ = Ogre::Vector3(
              static_cast<float>(previous_x), static_cast<float>(previous_y), static_cast<float>(previous_z)
            );
            Bounce(code);
        }
        else{
            position_ = Ogre::Vector3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
            local_x_ = tracking.local_x;
            local_z_ = tracking.local_z;
        }
        previous_ = Ogre::Vector3(
          static_cast<float>(previous_x), static_cast<float>(previous_y), static_cast<float>(previous_z)
        );
    }

    Ogre::Vector3 SnowboardRide::Rotate(const Ogre::Vector3& vector, const float angle){
        // 0x721722 / 0x66c9ee: M v, with M by rows (c, 0, s), (0, 1, 0), (-s, 0, c).
        const float s = std::sin(angle), c = std::cos(angle);
        return Ogre::Vector3(c * vector.x + s * vector.z, vector.y, - s * vector.x + c * vector.z);
    }

    int SnowboardRide::Mirror(const int code){
        // 0x71e560: the velocity bounces off the edge.
        const int angle = Ratan2(Trunc(velocity_.x), Trunc(velocity_.z)) & ANGLE_MASK;
        int wall = 0;
        if (code == TRACK_EDGE){
            const SnowboardCourse::Block& block = BlockAt(track_, block_);
            const int row = std::max(0, cell_) / ROW_TRIANGLES;
            wall = block.measures[EDGE_ANGLES + row] + PlacementAt(track_, block_).yaw + HALF_TURN;
        }
        else if (code >= TRACK_END && code <= TRACK_CLOSED_2) wall = track_heading_ + QUARTER_TURN;
        const int turn = ((HALF_TURN - (angle - (wall & (HALF_TURN - 1)))) * 2) & ANGLE_MASK;
        velocity_ = Rotate(velocity_, turn * RADIANS);
        return turn;
    }

    void SnowboardRide::Bounce(const int code){
        // 0x71e4ac.
        if (state_ == PUSHING || speed_ < constants_.bounce_stop_speed){
            velocity_.x = 0;
            velocity_.z = 0;
            return;
        }
        int angle = Mirror(code);
        if (angle > HALF_TURN) angle = TURN - angle;
        PickBounceState(angle);
    }

    void SnowboardRide::PickBounceState(const int angle){
        // 0x722935.
        size_t index = static_cast<size_t>(state_ * static_cast<int>(constants_.bounce_stride));
        if (speed_ > constants_.bounce_speed_1) ++ index;
        if (speed_ > constants_.bounce_speed_2) ++ index;
        if (angle > constants_.bounce_angle_1) index += 3;
        if (angle > constants_.bounce_angle_2) index += 3;
        if (index >= tables_.bounces.size()) return;
        int state = tables_.bounces[index];
        if (state == BOUNCE_NOTHING) return;
        if (state == BOUNCE_SLOW){
            sounds_.push_back(static_cast<int>(constants_.sound_bounce_slow));
            velocity_.x -= velocity_.x / constants_.bounce_slow;
            velocity_.z -= velocity_.z / constants_.bounce_slow;
            return;
        }
        if (state == SIDE_HIT && cell_ % static_cast<int>(constants_.bounce_side_cells) > constants_.bounce_side_cell)
            state = SIDE_HIT_OTHER;
        sounds_.push_back(static_cast<int>(constants_.sound_bounce));
        SetState(state);
    }

    int SnowboardRide::GetLoopSound() const{
        // 0x722a64: no sound while the rider is in the air.
        if (air_ > constants_.sound_loop_air) return 0;
        if (state_ < 0 || static_cast<size_t>(state_) >= tables_.sounds.size()) return 0;
        return tables_.sounds[state_];
    }

    int SnowboardRide::GetLoopVolume() const{
        const int volume = speed_ >> static_cast<int>(constants_.sound_loop_shift);
        return std::max(0, std::min(volume, static_cast<int>(constants_.sound_loop_cap)));
    }

    void SnowboardRide::UpdateCurve(){
        // 0x71f33e: blocks that curve turn the heading of the track along them.
        const SnowboardCourse::Block& block = BlockAt(track_, block_);
        const int radius = block.header[2];
        block_yaw_ = PlacementAt(track_, block_).yaw;
        if (radius > 0) curve_ = - Ratan2(local_z_, radius + local_x_);
        else if (radius < 0) curve_ = Ratan2(local_z_, - radius + static_cast<int>(block.points[SIDE - 1].x) - local_x_);
        else curve_ = 0;
        curve_ = ToShort(curve_);
        track_heading_ = (block_yaw_ + curve_) & ANGLE_MASK;
    }

    void SnowboardRide::UpdateCameraTarget(){
        // 0x71f428: the camera looks at the rider, no lower than the middle of the slope.
        const SnowboardCourse::Block& block = BlockAt(track_, block_);
        const SnowboardCourse::Placement& placement = PlacementAt(track_, block_);
        const int y = static_cast<int>(placement.position.y);
        const int near = ((y + (y + static_cast<int>(block.points[SIDE - 1].y))) >> 1) - y;
        const int far
          = (((y + static_cast<int>(block.points[LAST_ROW].y)) + (y + static_cast<int>(block.points[LAST_POINT].y))) >> 1) - y;
        int height = near;
        if (block.header[2] != 0){
            if (block.header[3] != 0) height = near + (far - near) * std::abs(curve_) / block.header[3];
        }
        else if (block.measures[Z_EDGES + 2] != 0) height = near + (far - near) * local_z_ / block.measures[Z_EDGES + 2];
        const int rider = Trunc(position_.y / UNIT) - y + static_cast<int>(constants_.camera_rider_lift);
        camera_target_ = Ogre::Vector3(
          position_.x / UNIT, static_cast<float>(std::min(height, rider) + y), position_.z / UNIT
        );
    }

    void SnowboardRide::UpdateCamera(){
        // 0x71f6d7.
        const int mode = state_ < static_cast<int>(tables_.camera_modes.size()) ? tables_.camera_modes[state_] : CAMERA_KEEP;
        if (mode != CAMERA_KEEP){
            int direction = track_heading_;
            if (mode == CAMERA_VELOCITY && speed_ > constants_.camera_follow_speed)
                direction = Ratan2(- Trunc(velocity_.x), - Trunc(velocity_.z)) & ANGLE_MASK;
            int difference = (direction - track_heading_) & ANGLE_MASK;
            if (difference > QUARTER_TURN && difference < TURN - QUARTER_TURN) direction = (direction + HALF_TURN) & ANGLE_MASK;
            difference = (direction - track_heading_) & ANGLE_MASK;
            const int clamp = static_cast<int>(constants_.camera_clamp);
            if (difference > clamp && difference < HALF_TURN) direction = track_heading_ + clamp;
            else if (difference > HALF_TURN && difference < TURN - clamp) direction = track_heading_ - clamp;
            const int rate = std::max(speed_ >> Shift(constants_.camera_rate_shift), static_cast<int>(constants_.camera_rate_min));
            const int target = (HALF_TURN - direction) & ANGLE_MASK;
            camera_yaw_ = Approach(target * RADIANS, camera_yaw_, rate * RADIANS);
        }
        int pitch = 0;
        if (BlockFlags(track_, block_) & BLOCK_CAMERA) pitch = static_cast<int>(constants_.camera_jump_pitch);
        else if (air_ > constants_.camera_air) pitch = static_cast<int>(constants_.camera_air_pitch);
        else pitch = BlockAt(track_, block_).header[1] * static_cast<int>(constants_.camera_slope_pitch);
        pitch += static_cast<int>(constants_.camera_pitch_offset);
        const int step = static_cast<int>(constants_.camera_pitch_step);
        const int change = std::max(- step, std::min(step, pitch - Trunc(camera_pitch_ * UNITS)));
        camera_pitch_ += change * RADIANS;
    }

    void SnowboardRide::UpdateGround(){
        // Past the end of the course of the story there is no ground (0x71ac72: 2^31).
        if (track_end_){
            ground_ = 2147483648.0f;
            return;
        }
        // 0x71e78e: the height of the plane of the triangle under the rider. The first row of a block is as
        // high as the last row of the block before it.
        if (cell_ < 0) return;
        const SnowboardCourse::Block& block = BlockAt(track_, block_);
        const SnowboardCourse::Block& before = block_ > 0 ? BlockAt(track_, block_ - 1) : block;
        const int row_start = block_ > 0 ? LAST_ROW : 0;
        Ogre::Vector3 corners[3];
        for (int corner = 0; corner < 3; ++ corner){
            const int point = block.triangles[cell_ * 3 + corner];
            corners[corner] = block.points[point];
            if (point < SIDE)
                corners[corner].y = before.points[row_start + point].y - before.points[row_start].y;
        }
        const Ogre::Vector3& a = corners[0];
        const Ogre::Vector3& b = corners[1];
        const Ogre::Vector3& c = corners[2];
        const int ax = static_cast<int>(a.x), ay = static_cast<int>(a.y), az = static_cast<int>(a.z);
        const int bx = static_cast<int>(b.x), by = static_cast<int>(b.y), bz = static_cast<int>(b.z);
        const int cx = static_cast<int>(c.x), cy = static_cast<int>(c.y), cz = static_cast<int>(c.z);
        const int nx = (ay - by) * (az - cz) - (ay - cy) * (az - bz);
        const int ny = (az - bz) * (ax - cx) - (az - cz) * (ax - bx);
        const int nz = (ax - bx) * (ay - cy) - (ax - cx) * (ay - by);
        int height = ny;
        if (ny != 0) height = (nx * (ax - local_x_) + nz * (az - local_z_)) / ny;
        height += ay;
        ground_ = static_cast<float>((height + static_cast<int>(PlacementAt(track_, block_).position.y)) << 12);
    }

    void SnowboardRide::MoveVertically(){
        // 0x722746: y is down.
        velocity_.y += fall_;
        position_.y += velocity_.y;
        if (!story_ && (BlockFlags(track_, block_) & BLOCK_SNAP) && air_ == 0) position_.y = ground_;
        if (position_.y > ground_){
            position_.y = ground_;
            fall_ = velocity_.y;
            velocity_.y = 0;
            air_ = 0;
            fired_[EVENT_LANDING] = true;
            if (fall_ > constants_.gravity) fall_ -= constants_.gravity;
            else fall_ = constants_.gravity;
        }
        else{
            ++ air_;
            fall_ = constants_.gravity;
        }
    }

    void SnowboardRide::UpdateTiltTargets(){
        // 0x71e8b6: the rider leans with the slope, while it is on it.
        if (air_ > constants_.tilt_air){
            tilt_target_x_ = 0;
            tilt_target_z_ = 0;
            return;
        }
        tilt_target_x_ = std::atan2(- normal_.z, normal_.y);
        tilt_target_z_ = std::atan2(normal_.x, normal_.y);
    }

    void SnowboardRide::SmoothTilt(){
        // 0x71ba3f.
        auto smooth = [](float& value, const float target, const int shift){
            const int difference = Trunc((target - value) * UNITS);
            if (difference == 0) return;
            int step = std::abs(difference) >> shift;
            if (step == 0) step = 1;
            if (difference < 0) step = - step;
            value += step * RADIANS;
        };
        smooth(tilt_z_, tilt_target_z_, Shift(constants_.tilt_z_shift));
        smooth(tilt_x_, tilt_target_x_, Shift(constants_.tilt_x_shift));
    }

    void SnowboardRide::ResetScript(){
        // 0x720984.
        pc_ = 0;
        depth_ = 0;
        branch_ = 0;
        push_frames_ = 0;
        pose_left_ = 0;
        frozen_ = false;
        armed_.fill(false);
        fired_.fill(false);
    }

    void SnowboardRide::RunState(){
        // 0x7206ab.
        const bool entered = !entered_;
        if (entered){
            ResetScript();
            entered_ = true;
            frames_ = 0;
        }
        switch (state_){
            case RIDING: case 7: Riding(); break;
            case PUSHING: Pushing(entered); break;
            case JUMP: case JUMP_RIGHT: case JUMP_LEFT: case BIG_JUMP:
                lean_ = 0;
                RunScript();
                FollowHeading();
                break;
            case SIDE_HIT: case SIDE_HIT_OTHER: SideHit(entered); break;
            case 10: case 12: case 14: Crash(entered); break;
            case 11: Tumble(entered); break;
            case 13: case 15: Recovering(entered); break;
            case 16: Starting(); break;
            case TURN_LEFT: Turning(entered, false); break;
            case TURN_RIGHT: Turning(entered, true); break;
            case 19: case 20: case 21: case 25: Standing(entered); break;
            case BRAKING: Braking(entered); break;
            case FALL_LEFT: Falling(entered, false); break;
            case 24: Falling(entered, true); break;
            // 26 is only its script (0x720d1e). 28 (0x722280) does nothing in the story, and in the Gold Saucer
            // turns the rider around after the goal. The others stand still with their scripts (0x722269).
            case 26: RunScript(); break;
            case 28: if (!story_) TurnAround(); break;
            default:
                RunScript();
                frozen_ = true;
                break;
        }
        ++ frames_;
    }

    void SnowboardRide::RunScript(){
        // 0x720d5d: an event that happened sends the script to its place, then the script runs until an
        // operation waits, and the pose goes on.
        for (int event = 0; event < EVENTS; ++ event){
            if (!armed_[event] || !fired_[event]) continue;
            pc_ = event_target_[event];
            fired_[event] = false;
            armed_[event] = false;
            pose_left_ = 0;
            break;
        }
        if (pose_left_ == 0){
            const std::vector<std::array<int, 4>>& script = rider_.scripts[state_];
            for (;;){
                std::array<int, 4> operation{};
                if (pc_ >= 0 && pc_ < static_cast<int>(script.size())) operation = script[pc_];
                if (operation[0] >= OPERATIONS) break;
                if (RunOperation(operation)) break;
            }
        }
        AdvancePose();
    }

    bool SnowboardRide::RunOperation(const std::array<int, 4>& operation){
        // The operations of the table at 0x947a88; true when the script waits.
        switch (operation[0]){
            case OP_END: return true;
            case OP_POSE:
                StartPose(operation[1], operation[2], operation[3]);
                ++ pc_;
                return true;
            case OP_LOOP:
                if (depth_ >= LOOPS) return true;
                ++ depth_;
                loop_start_[depth_] = pc_ + 1;
                loop_count_[depth_] = operation[1];
                ++ pc_;
                return false;
            case OP_LOOP_END:
                if (depth_ <= 0) return true;
                if (loop_count_[depth_] != 0){
                    -- loop_count_[depth_];
                    pc_ = loop_start_[depth_];
                }
                else{
                    ++ pc_;
                    -- depth_;
                }
                return false;
            case OP_GOTO:
                pc_ = operation[1];
                return false;
            case OP_ON_EVENT:
                if (operation[1] >= 0 && operation[1] < EVENTS){
                    armed_[operation[1]] = true;
                    fired_[operation[1]] = false;
                    event_target_[operation[1]] = operation[2];
                }
                ++ pc_;
                return false;
            case OP_YIELD: return true;
            case OP_STATE:
                SetState(operation[1]);
                return true;
            case OP_JUMP:
                velocity_.y = - operation[1] * constants_.jump_speed;
                fall_ = constants_.gravity;
                air_ = 1;
                ++ pc_;
                return false;
            case OP_WAIT_BUTTON:{
                uint16_t buttons = held_;
                if (operation[2] != 0) buttons = static_cast<uint16_t>(~buttons);
                const int mask = operation[1] >= 0 && operation[1] < static_cast<int>(tables_.script_buttons.size())
                  ? tables_.script_buttons[operation[1]] : 0;
                if ((buttons & mask) == 0) return true;
                ++ pc_;
                return false;
            }
            case OP_BRANCH:
                if (branch_ > 0 && branch_ < 4) pc_ = operation[branch_];
                else ++ pc_;
                return false;
            case OP_CLEAR_EVENT:
                if (operation[1] >= 0 && operation[1] < EVENTS) armed_[operation[1]] = false;
                ++ pc_;
                return false;
            case OP_PUSH:
                push_frames_ = operation[1];
                ++ pc_;
                return false;
            default:
                ++ pc_;
                return false;
        }
    }

    int SnowboardRide::PickJump() const{
        // 0x7215a7.
        if (speed_ > constants_.big_jump_speed){
            if (ground_flags_ & static_cast<int>(constants_.big_jump_cell)) return BIG_JUMP;
            if (BlockFlags(track_, block_) & static_cast<int>(constants_.big_jump_block)) return BIG_JUMP;
        }
        if (held_ & LEFT) return JUMP_LEFT;
        if (held_ & RIGHT) return JUMP_RIGHT;
        return JUMP;
    }

    void SnowboardRide::Steer(int turn){
        // 0x721643: turning bends the velocity, less in the air and at speed, and slows down.
        if (air_ > constants_.steer_air) return;
        const int speed = (speed_ * speed_) >> Shift(constants_.steer_speed_shift);
        const int scale = static_cast<int>(constants_.steer_scale);
        turn = (scale - speed) * turn / scale;
        if (air_ > constants_.steer_fade_air)
            turn = (turn * (static_cast<int>(constants_.steer_fade) - air_)) >> Shift(constants_.steer_fade_shift);
        const Ogre::Vector3 turned = Rotate(velocity_, (turn >> Shift(constants_.steer_angle_shift)) * RADIANS);
        const int drag = (static_cast<int>(constants_.steer_drag) - ((speed * std::abs(turn)) >> Shift(constants_.steer_drag_shift)))
          >> Shift(constants_.steer_drag_out_shift);
        velocity_.x = drag * turned.x / UNIT;
        velocity_.z = drag * turned.z / UNIT;
    }

    bool SnowboardRide::Crashes() const{
        // 0x7217ff: turning too hard too fast on the ground.
        if (air_ != 0) return false;
        return constants_.crash_turn - ((speed_ * speed_) >> Shift(constants_.crash_shift)) < turn_;
    }

    void SnowboardRide::FollowHeading(){
        // 0x722394: the rider faces the way it goes.
        if (speed_ < constants_.follow_speed) return;
        const float direction = std::atan2(velocity_.x, velocity_.z);
        heading_ = Approach(direction + PI, heading_, constants_.follow_rate);
    }

    void SnowboardRide::Riding(){
        // 0x720e9b.
        lean_ = 0;
        accel_shift_ = 0;
        branch_ = speed_ < constants_.stand_speed ? 1 : 0;
        RunScript();
        if ((pressed_ & CROSS) && air_ < constants_.jump_air) SetState(PickJump());
        else if (held_ & LEFT){
            if (speed_ > constants_.turn_speed) SetState(TURN_LEFT);
            else heading_ -= constants_.slow_turn;
        }
        else if (held_ & RIGHT){
            if (speed_ > constants_.turn_speed) SetState(TURN_RIGHT);
            else heading_ += constants_.slow_turn;
        }
        else if ((held_ & static_cast<int>(constants_.brake_buttons)) && speed_ > constants_.brake_speed) SetState(BRAKING);
        else if (speed_ < constants_.push_speed && (held_ & UP)) SetState(PUSHING);
        FollowHeading();
    }

    void SnowboardRide::Turning(const bool entered, const bool right){
        // 0x721002 (left) and 0x7212d7 (right).
        if (entered){
            turn_ = 0;
            turn_count_ = 0;
            accel_shift_ = 0;
            SetStartPose(rider_.state_poses[POSE_TURN_START]);
        }
        const uint16_t direction = right ? RIGHT : LEFT;
        const bool sharp = (held_ & static_cast<int>(constants_.sharp_turn_buttons)) != 0;
        int target = 0;
        if (held_ & direction)
            target = static_cast<int>(constants_.turn_target) + (sharp ? static_cast<int>(constants_.sharp_turn_extra) : 0);
        int step = sharp ? 2 : 1;
        if (target == 0) step *= 2;
        if (turn_ < target) turn_ = std::min(turn_ + step, target);
        else if (turn_ > target) turn_ = std::max(turn_ - step, 0);
        int amount = turn_;
        const int lean = static_cast<int>(constants_.turn_lean);
        if (amount > lean){
            const int over = (amount - lean) << Shift(constants_.turn_lean_shift);
            lean_ = (right ? over : - over) * RADIANS;
            amount = lean;
        }
        else lean_ = 0;
        Blend(
          -1, rider_.state_poses[right ? POSE_TURN_RIGHT : POSE_TURN_LEFT],
          static_cast<float>(amount << Shift(constants_.turn_blend_shift)) / UNIT
        );
        if (turn_ > lean) turn_count_ += turn_ >> Shift(constants_.turn_count_shift);
        else if (turn_count_ != 0) -- turn_count_;
        Steer(right ? turn_ : - turn_);
        FollowHeading();
        if (Crashes()) SetState(FALL_LEFT);
        else if ((pressed_ & CROSS) && air_ < constants_.jump_air) SetState(PickJump());
        else if (turn_ == 0){
            const uint16_t other = right ? LEFT : RIGHT;
            SetState((held_ & other) ? (right ? TURN_LEFT : TURN_RIGHT) : RIDING);
        }
        else if ((held_ & static_cast<int>(constants_.brake_buttons)) && speed_ > constants_.brake_speed) SetState(BRAKING);
        else if (speed_ < constants_.push_speed && (held_ & UP)) SetState(PUSHING);
    }

    void SnowboardRide::Pushing(const bool entered){
        // 0x721ad9: pushing off with a foot, and turning on the spot.
        if (entered) accel_shift_ = static_cast<int>(constants_.push_shift);
        if (push_frames_ != 0){
            const Ogre::Vector3 push = Rotate(Ogre::Vector3(0, 0, constants_.push_force), heading_);
            velocity_.x += push.x;
            velocity_.z += push.z;
            -- push_frames_;
        }
        const float turn
          = (static_cast<int>(constants_.push_turn) - (speed_ >> Shift(constants_.push_turn_shift))) * RADIANS;
        float change = 0;
        if (held_ & LEFT) change = - turn;
        else if (held_ & RIGHT) change = turn;
        if (change != 0){
            heading_ += change;
            velocity_ = Rotate(velocity_, change);
        }
        branch_ = (speed_ < constants_.push_stop_speed && (held_ & UP)) ? 0 : 1;
        RunScript();
        if (state_ != PUSHING) accel_shift_ = 0;
    }

    void SnowboardRide::SideHit(const bool entered){
        // 0x72187e: hitting an edge from the side makes the rider wobble.
        if (entered){
            const float keep = story_ ? constants_.side_keep_story : constants_.side_keep_gold_saucer;
            wobble_ = state_ == SIDE_HIT ? static_cast<int>(constants_.side_wobble)
              : static_cast<int>(constants_.side_wobble + constants_.side_wobble_range);
            lean_ = 0;
            velocity_.x *= keep;
            velocity_.z *= keep;
            accel_shift_ = 0;
            ++ hits_;
        }
        const int mask = static_cast<int>(constants_.side_random_mask);
        const int add = static_cast<int>(constants_.side_random_add);
        int random = 0;
        if (held_ & LEFT) random = - ((static_cast<int>(random_() & 0x7fff) & mask) + add);
        else if (held_ & RIGHT) random = (static_cast<int>(random_() & 0x7fff) & mask) + add;
        velocity_ = Rotate(velocity_, ToShort(random + wobble_) * RADIANS);
        if (wobble_ != 0){
            const int step = static_cast<int>(constants_.side_wobble_step);
            wobble_ += wobble_ <= 0 ? step : - step;
        }
        RunScript();
        FollowHeading();
    }

    void SnowboardRide::Slide(){
        // 0x722193: sliding on the ground after a crash, until slow or after a while.
        if (air_ > constants_.slide_air) return;
        velocity_.x -= velocity_.x * constants_.slide_friction;
        velocity_.z -= velocity_.z * constants_.slide_friction;
        if (speed_ < constants_.slide_slow) accel_shift_ = static_cast<int>(constants_.slide_shift);
        if ((branch_ == 0 && speed_ < constants_.slide_stop) || frames_ > constants_.slide_wait){
            accel_shift_ = 0;
            branch_ = 1;
        }
    }

    void SnowboardRide::Crash(const bool entered){
        // 0x722050.
        if (entered){
            if (state_ == 12) velocity_ = Ogre::Vector3(- velocity_.x, velocity_.y, - velocity_.z);
            velocity_.x *= constants_.crash_keep;
            velocity_.z *= constants_.crash_keep;
            lean_ = 0;
            accel_shift_ = 0;
            hits_ += static_cast<int>(constants_.crash_hits);
            // ff7.exe picks how to get up with a counter of its own; this one counts the frames.
            crash_branch_ = speed_ > constants_.crash_fast
              ? step_count_ % static_cast<int>(constants_.crash_variants) + 1 : 0;
        }
        if (push_frames_ != 0) Slide();
        RunScript();
        FollowHeading();
    }

    void SnowboardRide::Tumble(const bool entered){
        // 0x72214a.
        if (entered){
            lean_ = 0;
            ++ hits_;
        }
        Slide();
        RunScript();
        FollowHeading();
    }

    void SnowboardRide::Recovering(const bool entered){
        // 0x721c61: getting up, turned back down the track.
        if (entered){
            branch_ = crash_branch_;
            velocity_.x = 0;
            velocity_.z = 0;
            frozen_ = true;
        }
        RunScript();
        if (push_frames_ != 0) heading_ = Approach(track_heading_ * RADIANS, heading_, constants_.recover_rate);
    }

    void SnowboardRide::Standing(const bool entered){
        // 0x721ce6.
        if (entered){
            velocity_.x = 0;
            velocity_.z = 0;
            frozen_ = true;
        }
        branch_ = (held_ & UP) ? 1 : 0;
        RunScript();
    }

    void SnowboardRide::Braking(const bool entered){
        // 0x721d32.
        if (entered){
            wobble_ = 0;
            turn_ = 0;
            accel_shift_ = static_cast<int>(constants_.brake_shift);
        }
        const int target = ((held_ & static_cast<int>(constants_.brake_buttons)) && wobble_ == 0)
          ? static_cast<int>(constants_.brake_turn) : 0;
        const int step = static_cast<int>(constants_.brake_step);
        if (target > turn_) turn_ += step;
        else if (target < turn_) turn_ = std::max(turn_ - step, 0);
        const int angle = (turn_ << Shift(constants_.brake_blend_shift)) + static_cast<int>(constants_.brake_blend_offset);
        Blend(
          rider_.state_poses[POSE_BRAKE], rider_.state_poses[POSE_STAND], static_cast<float>(- Rsin(angle)) / UNIT
        );
        if (air_ == 0){
            velocity_.x -= velocity_.x * constants_.brake_friction;
            velocity_.z -= velocity_.z * constants_.brake_friction;
            FollowHeading();
        }
        if (turn_ == 0){
            SetState(RIDING);
            accel_shift_ = 0;
        }
    }

    void SnowboardRide::Fall(){
        // 0x721f8c: the rider spins, then stops spinning, and the fall is over.
        if (speed_ < constants_.fall_slow) fall_time_ = 0;
        if (fall_time_ != 0){
            if (wobble_ != spin_) spin_ += wobble_ >> Shift(constants_.fall_spin_shift);
            -- fall_time_;
        }
        else if (spin_ != 0) spin_ -= wobble_ >> 1;
        else fired_[EVENT_FALLEN] = true;
        heading_ += spin_ * RADIANS;
        RunScript();
    }

    void SnowboardRide::Falling(const bool entered, const bool right){
        // 0x721e8e (23) and 0x721f0d (24).
        if (entered){
            const int spin = static_cast<int>(constants_.fall_spin);
            wobble_ = right ? spin : - spin;
            spin_ = 0;
            fall_time_ = static_cast<int>(constants_.fall_time);
            lean_ = 0;
            accel_shift_ = 0;
            ++ hits_;
        }
        Steer(- turn_);
        Fall();
    }

    void SnowboardRide::Starting(){
        // 0x722235.
        RunScript();
        if (push_frames_ != 0 && (held_ & UP)) SetState(PUSHING);
    }

    void SnowboardRide::StartPose(const int pose, const int frames, const int easing){
        // 0x726c07.
        if (pose < 0 || pose >= static_cast<int>(rider_.poses.size())) return;
        pose_start_ = pose_;
        const std::vector<Placement>& target = rider_.poses[pose];
        for (size_t part = 0; part < pose_target_.size(); ++ part){
            pose_target_[part].turn = Ogre::Quaternion(target[part].rotation.Transpose());
            pose_target_[part].position = target[part].position;
        }
        pose_left_ = static_cast<float>(frames);
        pose_frames_ = static_cast<float>(frames);
        easing_ = easing;
    }

    void SnowboardRide::SetStartPose(const int pose){
        // 0x726b3e.
        if (pose < 0 || pose >= static_cast<int>(rider_.poses.size())) return;
        const std::vector<Placement>& start = rider_.poses[pose];
        for (size_t part = 0; part < pose_start_.size(); ++ part){
            pose_start_[part].turn = Ogre::Quaternion(start[part].rotation.Transpose());
            pose_start_[part].position = start[part].position;
        }
    }

    void SnowboardRide::Blend(const int from, const int to, const float amount){
        // 0x726ebb. ff7.exe blends the angles of the joints; the parts are blended here.
        if (to < 0 || to >= static_cast<int>(rider_.poses.size())) return;
        std::vector<PartPose> first = pose_start_;
        if (from >= 0 && from < static_cast<int>(rider_.poses.size())){
            const std::vector<Placement>& pose = rider_.poses[from];
            for (size_t part = 0; part < first.size(); ++ part){
                first[part].turn = Ogre::Quaternion(pose[part].rotation.Transpose());
                first[part].position = pose[part].position;
            }
        }
        const std::vector<Placement>& second = rider_.poses[to];
        for (size_t part = 0; part < pose_.size(); ++ part){
            const Ogre::Quaternion turn(second[part].rotation.Transpose());
            pose_[part].turn = Ogre::Quaternion::Slerp(amount, first[part].turn, turn, true);
            pose_[part].position = first[part].position + (second[part].position - first[part].position) * amount;
        }
    }

    void SnowboardRide::AdvancePose(){
        // 0x726caf, a frame at a time.
        if (pose_left_ == 0) return;
        pose_left_ = std::max(0.0f, pose_left_ - 1.0f);
        const float t = std::max(0.0f, std::min(1.0f, Ease(easing_, (pose_frames_ - pose_left_) / pose_frames_)));
        for (size_t part = 0; part < pose_.size(); ++ part){
            pose_[part].turn = Ogre::Quaternion::Slerp(t, pose_start_[part].turn, pose_target_[part].turn, true);
            pose_[part].position = pose_start_[part].position + (pose_target_[part].position - pose_start_[part].position) * t;
        }
    }

    SnowboardRide::Placement SnowboardRide::GetWorld() const{
        // 0x7206ab: (tilt * heading) * base, at the position. ff7.exe turns columns with it (0x66c9ee) and gives
        // the drawing the transpose of the product with the parts (0x727b9c), so turning rows takes the
        // transpose.
        const float s = std::sin(heading_), c = std::cos(heading_);
        const Ogre::Matrix3 heading(c, 0, s, 0, 1, 0, - s, 0, c);
        const std::array<float, 9>& b = tables_.base;
        const Ogre::Matrix3 base(b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]);
        Placement world;
        world.rotation = (TiltMatrix(tilt_x_, lean_, tilt_z_) * heading * base).Transpose();
        world.position = position_ / UNIT;
        return world;
    }

    std::vector<SnowboardRide::Placement> SnowboardRide::GetParts() const{
        const Placement world = GetWorld();
        std::vector<Placement> parts;
        for (const PartPose& part : pose_){
            Ogre::Matrix3 turn;
            part.turn.ToRotationMatrix(turn);
            Placement placement;
            placement.rotation = turn.Transpose() * world.rotation;
            placement.position = RowTimes(part.position, world.rotation) + world.position;
            parts.push_back(placement);
        }
        return parts;
    }

    bool SnowboardRide::IsFlyingIn() const{return intro_ > 0 && intro_ < constants_.intro_length;}

    Ogre::Matrix3 SnowboardRide::GetCameraTurn() const{
        if (!IsFlyingIn()) return ViewMatrix(camera_pitch_, camera_yaw_, 0);
        // 0x719d2a: the camera comes from above and behind, turning around the rider.
        const int shift = static_cast<int>(constants_.intro_shift);
        const int pitch = ((intro_ * static_cast<int>(constants_.intro_pitch_mul)) >> shift)
          - static_cast<int>(constants_.intro_pitch_sub);
        const int yaw = static_cast<int>(constants_.intro_yaw_base)
          - ((intro_ << static_cast<int>(constants_.intro_yaw_shift)) >> shift);
        // The yaw of the camera is the one that follows the rider, plus how far the fly-in is from its end.
        return ViewMatrix(pitch * RADIANS, camera_yaw_ + (yaw - HALF_TURN) * RADIANS, 0);
    }

    Ogre::Vector3 SnowboardRide::GetCameraOffset() const{
        if (!IsFlyingIn()) return Ogre::Vector3(0, constants_.camera_height, constants_.camera_distance);
        const int shift = static_cast<int>(constants_.intro_shift);
        const int height = ((intro_ << static_cast<int>(constants_.intro_height_shift)) >> shift)
          + static_cast<int>(constants_.intro_height_base);
        const int distance = ((intro_ * static_cast<int>(constants_.intro_distance_mul)) >> shift)
          + static_cast<int>(constants_.intro_distance_base);
        return Ogre::Vector3(0, static_cast<float>(height), static_cast<float>(distance));
    }

    Ogre::Vector3 SnowboardRide::GetCameraPosition() const{
        // view = turn * (p - target) + offset is 0 at the camera.
        return camera_target_ - GetCameraTurn().Transpose() * GetCameraOffset();
    }
}
