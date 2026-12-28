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
#include "modules/minigame/HighwayGame.h"

namespace VGears{

    namespace{

        const float PI = 3.14159265f;

        /** A number of ff7.exe in 256ths of a unit. */
        float Units(const int value){return value / 256.0f;}

        /** An angle of ff7.exe in radians. */
        float Radians(const int angle){return angle * PI / 2048;}

        /** Two circles along each body, for collisions: where they are ahead of it, and how big. */
        struct Shape{
            int first;
            int second;
            int first_radius;
            int second_radius;
        };

        float Angle(const float from_x, const float from_z, const float to_x, const float to_z){
            return std::atan2(to_z - from_z, to_x - from_x);
        }

        /** An angle of ff7.exe (4096 to the turn) for one in radians, from 0 to 4095. */
        int ToExeAngle(const float radians){
            return static_cast<int>(std::lround(radians * 2048 / PI)) & 0xFFF;
        }

        float Clamp(const float value, const float low, const float high){
            return std::max(low, std::min(high, value));
        }

        /* ff7.exe moves twice as much along the road as across it with the same push. */
        void Push(HighwayGame::Body& body, const float amount, const float angle){
            body.speed_x += std::cos(angle) * amount;
            body.speed_z += std::sin(angle) * amount * 2;
        }

        /** What is left of a speed after a frame. */
        void Slow(HighwayGame::Body& body, const HighwayGame::Rules& rules){
            if (rules.friction_divisor == 0) return;
            const float left = static_cast<float>(1 << rules.friction_shift) / rules.friction_divisor;
            body.speed_x *= left;
            body.speed_z *= left;
        }

        void Move(HighwayGame::Body& body){
            body.x += body.speed_x;
            body.z += body.speed_z;
        }

        /**
         * Whether two bodies touch, and then the angle from the second one to the first.
         */
        bool Touch(
          const HighwayGame::Body& a, const Shape& a_shape, const float a_extra,
          const HighwayGame::Body& b, const Shape& b_shape, float& angle
        ){
            for (int i = 0; i < 4; ++ i){
                const int a_offset = i % 2 == 0 ? a_shape.first : a_shape.second;
                const int b_offset = i < 2 ? b_shape.first : b_shape.second;
                const float reach = (i % 2 == 0 ? a_shape.first_radius : a_shape.second_radius)
                  + (i < 2 ? b_shape.first_radius : b_shape.second_radius) + a_extra;
                const float x = a.x - b.x;
                const float z = (a.z + a_offset) - (b.z + b_offset);
                if (std::hypot(x, z) >= reach) continue;
                angle = std::atan2(z, x);
                return true;
            }
            return false;
        }

        /** Throws two bodies that touch apart. */
        void Bump(
          HighwayGame::Body& a, HighwayGame::Body& b, const float angle, const float a_part,
          const float speed
        ){
            const float x = std::cos(angle) * speed;
            const float z = std::sin(angle) * speed * 2;
            a.speed_x = x * a_part;
            a.speed_z = z * a_part;
            b.speed_x = -x;
            b.speed_z = -z;
        }
    }

    // The constants are taken by reference in places, so they need a definition (before C++17).
    const int HighwayGame::FRAME_RATE;
    const int HighwayGame::CHARACTER_COUNT;
    const int HighwayGame::ENEMY_SLOTS;
    const int HighwayGame::ENEMY_KINDS;

    bool HighwayGame::Rules::Set(const std::string& rule, const int value){
#define VGEARS_HIGHWAY_RULE_SET(name) if (rule == #name){name = value; set_.insert(rule); return true;}
        VGEARS_HIGHWAY_RULES(VGEARS_HIGHWAY_RULE_SET)
#undef VGEARS_HIGHWAY_RULE_SET
        return false;
    }

    bool HighwayGame::Rules::IsComplete() const{return set_.size() == Names().size();}

    const std::vector<std::string>& HighwayGame::Rules::Names(){
#define VGEARS_HIGHWAY_RULE_NAME(name) #name,
        static const std::vector<std::string> names = {VGEARS_HIGHWAY_RULES(VGEARS_HIGHWAY_RULE_NAME)};
#undef VGEARS_HIGHWAY_RULE_NAME
        return names;
    }

    void HighwayGame::Start(const Rules& rules, const Course& course, const unsigned int seed){
        rules_ = rules;
        course_ = course;
        course_.duration = std::max(0, course.duration);
        player_ = Body();
        player_.z = Units(rules_.player_start_z);
        truck_ = Body();
        truck_.z = Units(rules_.truck_start_z);
        ball_ = Body();
        ball_.x = Units(rules_.ball_start_x);
        ball_.z = Units(rules_.ball_start_z);
        ball_active_ = false;
        ball_timer_ = 0;
        ball_heading_ = PI / 2;
        tilt_ = 0;
        enemies_.clear();
        health_.fill(rules_.health_full);
        random_.seed(seed);
        random_spawns_ = true;
        next_id_ = 0;
        frame_ = 0;
        travelled_ = 0;
        speed_ = rules_.road_speed;
        events_ = Events();
        ending_ = false;
        ending_over_ = false;
        ending_frame_ = 0;
        cloud_pose_ = 0;
        truck_pose_ = 0;
        player_script_ = Scripted();
        truck_script_ = Scripted();
        ball_script_ = Scripted();
        score_ = 0;
        swing_ = 0;
        lean_ = 0;
        truck_timer_ = 0;
        truck_heading_ = 0;
    }

    void HighwayGame::Step(const Controls& controls){
        events_ = Events();
        if (IsFinished()) return;
        if (!ending_ && course_.ending > 0 && GetDistance() >= course_.ending) StartEnding();
        if (ending_) UpdateEnding();
        // In the story the ending is a scene: everything follows its recorded path.
        const bool scene = ending_ && !course_.arcade;
        if (GetDistance() >= course_.enemies_leave){
            for (Enemy& enemy : enemies_) enemy.leaving = true;
        }
        else if (random_spawns_ && frame_ >= rules_.first_spawn_frame) Spawn();
        if (!ball_active_ && course_.motor_ball > 0 && GetDistance() >= course_.motor_ball){
            ball_active_ = true;
            events_.ball_appeared = true;
        }
        if (scene){
            if (Follow(player_script_, player_)){
                cloud_pose_ = rules_.story_cloud_pose;
                truck_pose_ = rules_.story_truck_pose;
            }
            // Once his path has ended, Cloud rides off while he poses.
            if (player_script_.path < 0 && cloud_pose_ > 1){
                player_.x -= Units(rules_.drift_x);
                player_.z += Units(rules_.drift_z);
            }
            Follow(truck_script_, truck_);
            Follow(ball_script_, ball_);
        }
        else{
            Controls held = controls;
            // At the end of the arcade the player has no say, and Cloud goes to a side of the road.
            if (course_.steer > 0 && GetDistance() >= course_.steer){
                held = Controls();
                held.left = player_.x > Units(rules_.steer_max);
                held.right = player_.x < Units(rules_.steer_min);
            }
            else if (ending_) held = Controls();
            MovePlayer(held);
            MoveTruck();
            if (ball_active_) MoveBall();
        }
        for (Enemy& enemy : enemies_) SteerEnemy(enemy);
        if (!ending_) UpdateSword();
        UpdateEnemyStates();
        if (!scene){
            KeepOnRoad();
            Collide();
        }
        if (cloud_pose_ > 1) -- cloud_pose_;
        if (truck_pose_ > 1) -- truck_pose_;
        travelled_ += speed_;
        if (ending_){
            ++ ending_frame_;
            ending_over_ = ending_frame_ >= (course_.arcade ? rules_.arcade_frames : rules_.story_frames);
        }
        ++ frame_;
    }

    void HighwayGame::StartEnding(){
        ending_ = true;
        ending_frame_ = 0;
        events_.ending_started = true;
        swing_ = 0;
        if (course_.arcade){
            cloud_pose_ = rules_.arcade_cloud_pose;
            truck_pose_ = rules_.arcade_truck_pose;
            return;
        }
        tilt_ = 0;
        lean_ = 0;
        cloud_pose_ = 0;
        player_script_ = {rules_.story_cloud_path, 0, Units(rules_.story_cloud_x), Units(rules_.story_cloud_z)};
        truck_script_ = {rules_.story_truck_path, 0, Units(rules_.story_truck_x), Units(rules_.story_truck_z)};
        ball_script_ = {rules_.story_ball_path, 0, Units(rules_.story_ball_x), Units(rules_.story_ball_z)};
        ball_active_ = true;
    }

    void HighwayGame::UpdateEnding(){
        const int after = course_.arcade ? rules_.arcade_brake_after : rules_.story_brake_after;
        const int brake = course_.arcade ? rules_.arcade_brake : rules_.story_brake;
        if (ending_frame_ > after) speed_ = std::max(0, speed_ - brake);
        if (course_.arcade && ending_frame_ == rules_.arcade_jump_frame){
            player_.z -= Units(rules_.arcade_cloud_back);
            truck_.z += Units(rules_.arcade_truck_forward);
            events_.braked = true;
        }
        if (!course_.arcade && ending_frame_ == rules_.story_brake_sound) events_.braked = true;
        events_.silenced = ending_frame_ == (
          course_.arcade ? rules_.sound_silence_arcade : rules_.sound_silence_story
        );
        events_.faded = ending_frame_ == (course_.arcade ? rules_.sound_fade_arcade : rules_.sound_fade_story);
    }

    bool HighwayGame::Follow(Scripted& script, Body& body){
        if (script.path < 0) return false;
        if (script.path >= static_cast<int>(course_.paths.size())){
            script.path = -1;
            return false;
        }
        const std::vector<int>& path = course_.paths[script.path];
        const int frames = static_cast<int>(path.size() / 3);
        // A path has ended one frame before its last one, and its body stays there.
        if (script.frame >= frames - 1) return false;
        // The paths are in halves of a unit, and mirrored across the road.
        body.x = script.x - path[script.frame * 3] / 2.0f;
        body.z = script.z + path[script.frame * 3 + 2] / 2.0f;
        body.speed_x = 0;
        body.speed_z = 0;
        if (++ script.frame < frames - 1) return false;
        script.path = -1;
        return true;
    }

    int HighwayGame::EndingLength(const Rules& rules, const bool arcade){
        const int frames = arcade ? rules.arcade_frames : rules.story_frames;
        const int after = arcade ? rules.arcade_brake_after : rules.story_brake_after;
        const int brake = arcade ? rules.arcade_brake : rules.story_brake;
        long long travelled = 0;
        int speed = rules.road_speed;
        for (int frame = 0; frame < frames && speed > 0; ++ frame){
            if (frame > after) speed = std::max(0, speed - brake);
            travelled += speed;
        }
        return static_cast<int>(travelled / 256) + 1;
    }

    bool HighwayGame::AddEnemy(const int slot, const int kind, const float x, const float z){
        if (slot < 0 || slot >= ENEMY_SLOTS || kind < 0 || kind >= ENEMY_KINDS) return false;
        auto place = enemies_.begin();
        while (place != enemies_.end() && place->slot < slot) ++ place;
        if (place != enemies_.end() && place->slot == slot) return false;
        Enemy enemy;
        enemy.id = next_id_ ++;
        enemy.slot = slot;
        enemy.kind = kind;
        const int health[ENEMY_KINDS] = {rules_.enemy_health_0, rules_.enemy_health_1, rules_.enemy_health_2};
        enemy.health = health[kind];
        enemy.x = x;
        enemy.z = z;
        enemy.heading = PI / 2;
        enemies_.insert(place, enemy);
        return true;
    }

    int HighwayGame::GetHealth(const int character) const{
        if (character < 0 || character >= CHARACTER_COUNT) return 0;
        return health_[character];
    }

    void HighwayGame::Spawn(){
        const int x[ENEMY_SLOTS] = {rules_.spawn_x_left, rules_.spawn_x_middle, rules_.spawn_x_right};
        for (int slot = 0; slot < ENEMY_SLOTS; ++ slot){
            if (Random(rules_.spawn_chance) == 0)
                AddEnemy(slot, Random(ENEMY_KINDS), Units(x[slot]), Units(rules_.spawn_z));
        }
    }

    void HighwayGame::MovePlayer(const Controls& controls){
        // A swing starts as soon as the one before ends, if a button is held.
        if (swing_ == 0 && controls.slash_left) swing_ = rules_.swing_frames;
        else if (swing_ == 0 && controls.slash_right) swing_ = -rules_.swing_frames;

        const int across = (controls.right ? 1 : 0) - (controls.left ? 1 : 0);
        const int along = (controls.forward ? 1 : 0) - (controls.back ? 1 : 0);
        const bool steering = across != 0 || along != 0;
        const float angle = std::atan2(static_cast<float>(along), static_cast<float>(across));
        if (steering) Push(player_, Units(rules_.player_push), angle);
        Slow(player_, rules_);
        Move(player_);
        if (controls.right && tilt_ < rules_.tilt_max) tilt_ += rules_.tilt_step;
        if (controls.left && tilt_ > -rules_.tilt_max) tilt_ -= rules_.tilt_step;
        if (!steering){
            if (tilt_ > rules_.tilt_return) tilt_ -= rules_.tilt_return;
            else if (tilt_ < -rules_.tilt_return) tilt_ += rules_.tilt_return;
            else tilt_ = 0;
        }
        tilt_ = std::max(-rules_.tilt_max, std::min(rules_.tilt_max, tilt_));

        // The lean is kept in the units of ff7.exe: it adds half of the cosine of the way he steers.
        if (steering)
            lean_ = Clamp(lean_ + std::cos(angle) * 2048, -rules_.lean_max, rules_.lean_max);
        else if (lean_ > rules_.lean_dead) lean_ -= rules_.lean_return;
        else if (lean_ < -rules_.lean_dead) lean_ += rules_.lean_return;
        else lean_ = 0;
    }

    void HighwayGame::MoveTruck(){
        // It wanders in short bursts.
        if (truck_.z > Units(rules_.truck_max_z)){
            truck_timer_ = 1;
            truck_heading_ = -PI / 2;
        }
        if (truck_.z < Units(rules_.truck_min_z)){
            truck_timer_ = 1;
            truck_heading_ = PI / 2;
        }
        if (truck_timer_ == 0){
            if (Random(4096) >= rules_.truck_burst_chance) return;
            truck_timer_ = rules_.truck_burst_frames;
            truck_heading_ = Radians(Random(4096));
            Slow(truck_, rules_);
            return;
        }
        -- truck_timer_;
        Push(truck_, Units(rules_.truck_push), truck_heading_);
        Move(truck_);
        Slow(truck_, rules_);
    }

    void HighwayGame::MoveBall(){
        // It picks the way to the truck now and then, and pushes that way for a while.
        if (ball_.z > Units(rules_.ball_max_z)){
            ball_timer_ = 1;
            ball_heading_ = -PI / 2;
        }
        if (ball_.z < Units(rules_.ball_min_z)){
            ball_timer_ = 1;
            ball_heading_ = PI / 2;
        }
        if (ball_timer_ > 0){
            -- ball_timer_;
            Push(ball_, Units(rules_.ball_push), ball_heading_);
        }
        else if (Random(4096) < rules_.ball_chance){
            ball_heading_ = Angle(ball_.x, ball_.z, truck_.x, truck_.z);
            ball_timer_ = Random(rules_.ball_frames + 1);
        }
        Slow(ball_, rules_);
        Move(ball_);
    }

    int HighwayGame::GetLeanFrame() const{
        const int tilt = std::abs(tilt_) < rules_.tilt_dead ? 0 : tilt_;
        if (tilt == 0 || swing_ != 0) return -1;
        const int frame = static_cast<int>(
          std::floor(static_cast<float>(tilt) / (1 << rules_.tilt_shift))
          + std::floor(lean_ / (1 << rules_.lean_shift))
        ) + rules_.lean_center;
        return std::max(rules_.lean_first_frame, std::min(rules_.lean_last_frame, frame));
    }

    void HighwayGame::SteerEnemy(Enemy& enemy){
        int speed = 0;
        if (enemy.leaving){
            speed = rules_.leaving_speed;
            enemy.heading = -PI / 2;
        }
        else{
            const float to_truck = Angle(enemy.x, enemy.z, truck_.x, truck_.z);
            const float to_player = Angle(enemy.x, enemy.z, player_.x, player_.z);
            if (enemy.kind == 0){
                // This one doesn't stop when hit.
                speed = rules_.enemy_speed_0;
                enemy.heading = to_truck;
                if (swing_ != 0
                  && std::hypot(player_.x - enemy.x, player_.z - enemy.z) < rules_.flee_distance
                ){
                    speed = rules_.flee_speed;
                    enemy.heading = to_player + PI;
                }
            }
            else{
                speed = enemy.kind == 1 ? rules_.enemy_speed_1 : rules_.enemy_speed_2;
                if (enemy.state == HIT) speed = 0;
                if (enemy.kind == 2 && enemy.chase_timer == 0 && Random(rules_.swerve_chance) == 0)
                    enemy.chase_timer = Random(rules_.swerve_frames);
                if (enemy.kind == 2 && enemy.chase_timer > 0){
                    -- enemy.chase_timer;
                    enemy.heading = to_player + Radians(rules_.swerve_angle);
                }
                else enemy.heading = to_truck;
            }
            // From behind they catch up fast.
            if (enemy.z < Units(rules_.enemy_min_z)){
                speed = rules_.return_speed;
                enemy.heading = PI / 2;
            }
        }
        Push(enemy, Units(speed), enemy.heading);
        Slow(enemy, rules_);
        Move(enemy);
        if (!enemy.leaving) enemy.z = std::min(enemy.z, Units(rules_.enemy_max_z));
    }

    void HighwayGame::UpdateSword(){
        if (swing_ == 0) return;
        const bool left = swing_ > 0;
        swing_ += left ? -1 : 1;
        // The part of the swing that hits, which is longer to the right.
        const bool hits = left
          ? (swing_ > rules_.left_hit_after && swing_ < rules_.left_hit_before)
          : (swing_ > rules_.right_hit_after && swing_ < rules_.right_hit_before);
        if (!hits) return;
        events_.swing_window = true;
        for (Enemy& enemy : enemies_){
            if (enemy.state == DYING) continue;
            if (std::hypot(enemy.x - player_.x, enemy.z - player_.z) >= rules_.sword_reach) continue;
            const int angle = ToExeAngle(Angle(player_.x, player_.z, enemy.x, enemy.z));
            const bool reached = left
              ? (angle > rules_.left_angle_above && angle < rules_.left_angle_below)
              : (angle < rules_.right_angle_below || angle > rules_.right_angle_above);
            if (!reached) continue;
            events_.sword_hit = true;
            HitEnemy(enemy, rules_.sword_damage);
        }
    }

    void HighwayGame::UpdateEnemyStates(){
        for (Enemy& enemy : enemies_){
            if (enemy.state == HIT && -- enemy.timer <= 0) enemy.state = RIDING;
            else if (enemy.state == DYING){
                enemy.z -= enemy.fall_speed;
                enemy.fall_speed += Units(rules_.fall_acceleration);
                -- enemy.timer;
            }
        }
        const float leaving_z = Units(rules_.leaving_z);
        enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(), [leaving_z](const Enemy& enemy){
            if (enemy.state == DYING && enemy.timer <= 0) return true;
            return enemy.leaving && enemy.z < leaving_z;
        }), enemies_.end());
    }

    void HighwayGame::KeepOnRoad(){
        const float limit = GetRoadLimit();
        player_.x = Clamp(player_.x, -limit, limit);
        player_.z = Clamp(player_.z, Units(rules_.player_min_z), Units(rules_.player_max_z));
        truck_.x = Clamp(truck_.x, -limit, limit);
        const float ball_limit = limit - Units(rules_.ball_margin);
        if (ball_active_) ball_.x = Clamp(ball_.x, -ball_limit, ball_limit);
        for (Enemy& enemy : enemies_) enemy.x = Clamp(enemy.x, -limit, limit);
    }

    void HighwayGame::Collide(){
        const Shape player_shape = {
          rules_.player_first, rules_.player_second, rules_.player_first_radius, rules_.player_second_radius
        };
        const Shape enemy_shape = {
          rules_.enemy_first, rules_.enemy_second, rules_.enemy_first_radius, rules_.enemy_second_radius
        };
        const Shape truck_shape = {
          rules_.truck_first, rules_.truck_second, rules_.truck_first_radius, rules_.truck_second_radius
        };
        const Shape ball_shape = {
          rules_.ball_first, rules_.ball_second, rules_.ball_first_radius, rules_.ball_second_radius
        };
        const float bump = Units(rules_.bump_speed);
        const float widening = std::floor(std::abs(lean_) / (1 << rules_.lean_widening_shift));
        float angle = 0;
        // Cloud and the truck only bounce off each other.
        if (Touch(player_, player_shape, widening, truck_, truck_shape, angle))
            Bump(player_, truck_, angle, 0.5f, bump);
        for (Enemy& enemy : enemies_){
            if (!Touch(player_, player_shape, widening, enemy, enemy_shape, angle)) continue;
            events_.collided = true;
            Bump(player_, enemy, angle, 0.5f, bump);
            Damage(0, rules_.damage_cloud);
            if (enemy.state != DYING) HitEnemy(enemy, rules_.bump_damage);
        }
        for (Enemy& enemy : enemies_){
            if (!Touch(truck_, truck_shape, 0, enemy, enemy_shape, angle)) continue;
            events_.collided = true;
            Bump(truck_, enemy, angle, 1, bump);
            HitTruck(angle + PI);
        }
        if (ball_active_){
            if (Touch(player_, player_shape, widening, ball_, ball_shape, angle)){
                events_.collided = true;
                Bump(player_, ball_, angle, 0.5f, bump);
                Damage(0, rules_.damage_cloud);
            }
            if (Touch(truck_, truck_shape, 0, ball_, ball_shape, angle)){
                events_.collided = true;
                Bump(truck_, ball_, angle, 1, bump);
                HitTruck(angle + PI);
            }
        }
        for (size_t i = 0; i < enemies_.size(); ++ i){
            Enemy& enemy = enemies_[i];
            if (ball_active_ && Touch(enemy, enemy_shape, 0, ball_, ball_shape, angle)){
                // The enemy flies off twice as fast, and the ball stops.
                Bump(enemy, ball_, angle, 2, bump);
                ball_.speed_x = 0;
                ball_.speed_z = 0;
                HitEnemy(enemy, rules_.ball_damage);
            }
            for (size_t j = i + 1; j < enemies_.size(); ++ j){
                Enemy& a = enemies_[i];
                Enemy& b = enemies_[j];
                if (!Touch(a, enemy_shape, 0, b, enemy_shape, angle)) continue;
                Bump(a, b, angle, 1, bump);
                // A falling one takes others with it.
                if (b.state == DYING && a.state != DYING) HitEnemy(a, rules_.falling_damage);
                else if (a.state == DYING && b.state != DYING) HitEnemy(b, rules_.falling_damage);
            }
        }
    }

    void HighwayGame::HitEnemy(Enemy& enemy, const int amount){
        // It falls with the hit that comes after its health has run out.
        if (enemy.health < 1){
            events_.enemy_defeated = true;
            int riding = 0;
            for (const Enemy& other : enemies_) if (other.state != DYING) ++ riding;
            if (riding != 1) events_.enemy_defeated_among_others = true;
            score_ += rules_.score_enemy;
            enemy.state = DYING;
            enemy.timer = rules_.dying_frames;
            enemy.fall_speed = 0;
            return;
        }
        enemy.health -= amount;
        enemy.state = HIT;
        enemy.timer = rules_.hit_frames;
    }

    void HighwayGame::HitTruck(const float angle){
        if (score_ > 0) score_ -= rules_.score_truck_hit;
        // Who is hit depends on the corner of the truck, from the front right one round to the left.
        const int corners[4] = {rules_.corner_0, rules_.corner_1, rules_.corner_2, rules_.corner_3};
        const int character = corners[ToExeAngle(angle) / 1024];
        if (character >= 0 && character < CHARACTER_COUNT) Damage(character, rules_.damage_truck);
    }

    void HighwayGame::Damage(const int character, const int amount){
        health_[character] = std::max(0, health_[character] - amount);
        if (health_[character] > 0) return;
        // Once someone has no health left, a passenger who has takes the hit too.
        int other = -1;
        for (int i = 0; i < CHARACTER_COUNT - 1; ++ i){
            const int passenger = (character + i) % (CHARACTER_COUNT - 1) + 1;
            if (health_[passenger] > 0) other = passenger;
        }
        if (other >= 0) health_[other] = std::max(0, health_[other] - amount);
    }
}
