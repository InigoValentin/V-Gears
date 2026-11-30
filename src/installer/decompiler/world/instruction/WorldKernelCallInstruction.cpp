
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

#include <iostream>
#include <sstream>
#include <vector>
#include <boost/format.hpp>
#include "decompiler/world/instruction/WorldKernelCallInstruction.h"
#include "decompiler/world/WorldEngine.h"
#include "decompiler/world/WorldCodeGenerator.h"
#include "decompiler/world/WorldDisassembler.h"

namespace{

    /**
     * Builds a call with parameters from the stack.
     *
     * The parameters of the kernel functions are pushed in order, so the first one is the deepest.
     *
     * @param[in,out] stack The value stack.
     * @param[in] name Name of the function.
     * @param[in] count Number of parameters to pop.
     * @return The call.
     */
    std::string Call(ValueStack& stack, const std::string& name, const unsigned int count){
        std::vector<std::string> parameters(count);
        for (unsigned int i = count; i > 0; -- i) parameters[i - 1] = stack.Pop()->GetString();
        std::string call = name + "(";
        for (unsigned int i = 0; i < count; ++ i) call += (i == 0 ? "" : ", ") + parameters[i];
        return call + ");";
    }
}

void WorldKernelCallInstruction::ProcessInst(
    Function& function, ValueStack &stack, Engine *engine, CodeGenerator *code_gen
){
    std::string func;
    // The opcodes 0x204 to 0x2FF run a function of an entity: the type of the entity is in the
    // stack and the number of the function is the opcode minus 0x204 (0x75B0D0 of ff7.exe).
    if (opcode_ >= 0x204 && opcode_ < 0x300){
        const std::string model = stack.Pop()->GetString();
        code_gen->AddOutputLine(
          "CallFunction(" + model + ", " + std::to_string(opcode_ - 0x204) + ");"
        );
        return;
    }
    switch (opcode_){
        // A return can be in the middle of a function, and Lua only allows it at the end of a block.
        case 0x203: func = "do return end"; break;
        case 0x317: func = "TriggerBattle(" + stack.Pop()->GetString() + ");"; break;
        case 0x324:
            // x, y, w, h
            func = Call(stack, "SetWindowDimensions", 4);
            break;
        case 0x32D: func = "WaitForWindowReady();"; break;
        case 0x325: func = "SetWindowMessage(" + stack.Pop()->GetString() + ");"; break;
        // Turns the active entity to the one of a type, plus an angle.
        case 0x333: func = Call(stack, "FaceEntity", 2); break;
        // Turns the active entity to a point.
        case 0x321: func = Call(stack, "TurnToPoint", 1); break;
        // Puts the active entity where the one of a type is.
        case 0x347: func = Call(stack, "MoveToEntity", 1); break;
        // The active entity goes back to where it was.
        case 0x30d: func = "UndoActiveEntityMovement();"; break;
        // The player gets off the vehicle.
        case 0x331: func = "LeaveVehicle();"; break;
        // The active entity goes away (the Chocobo that is set free).
        case 0x332: func = "RemoveActiveEntity();"; break;
        // If the player can use the active entity.
        case 0x354: func = Call(stack, "SetActiveEntityInteractive", 1); break;
        case 0x308:
            func = Call(stack, "SetActiveEntityMeshCoordinates", 2);
            break;
        case 0x309:
            func = Call(stack, "SetActiveEntityMeshCoordinatesInMesh", 2);
            break;
        case 0x32e: func = "WaitForMessageAcknowledge();"; break;
        case 0x32c:
            // Mode, Permanency.
            func = Call(stack, "SetWindowParameters", 2);
            break;
        case 0x318:
            func = Call(stack, "EnterFieldScene", 2);
            break;
        case 0x348:
            func = Call(stack, "FadeIn", 2);
            break;
        case 0x33b:
            func = Call(stack, "FadeOut", 2);
            break;
        case 0x310:
            func = Call(stack, "SetActivePoint", 2);
            break;
        case 0x311:
            func = Call(stack, "SetLightMeshCoordinates", 2);
            break;
        case 0x312:
            func = Call(stack, "SetLightMeshCoordinatesInMesh", 2);
            break;
        case 0x31D: func = "PlaySoundEffect(" + stack.Pop()->GetString() + ");"; break;
        case 0x328: func = "SetActiveEntityDirection(" + stack.Pop()->GetString() + ");"; break;
        case 0x336: // Honor walk mesh.
        case 0x303:
            func = "SetActiveEntityMovespeed(" + stack.Pop()->GetString() + ");";
            break;
        case 0x304:
            func = "SetActiveEntityDirectionAndFacing(" + stack.Pop()->GetString() + ");";
            break;
        case 0x32b: func = "SetBattleLock(" + stack.Pop()->GetString() + ");"; break;
        case 0x305: func = "SetWaitFrames(" + stack.Pop()->GetString() + ");"; break;
        case 0x33e: func = "SetWorldMusic(" + stack.Pop()->GetString() + ");"; break;
        case 0x306: func = "Wait();"; break;
        case 0x350: func = "SetMeteorTexture(" + stack.Pop()->GetString() + ");"; break;
        case 0x34b:
            {
                std::string type = stack.Pop()->GetString();
                switch (std::stoi(type)){
                    case 0: type = "yellow"; break;
                    case 1: type = "green"; break;
                    case 2: type = "blue"; break;
                    case 3: type = "black"; break;
                    case 4: type = "gold"; break;
                }
                func = "SetChocoboType(\"" + type + "\");";
            }
            break;
        case 0x34c:
            {
                std::string type = stack.Pop()->GetString();
                switch (std::stoi(type)){
                    case 0: type = "red"; break;
                    case 1: type = "blue"; break;
                    // HACK - not really supported, but works.
                    case -1: type = "gold"; break;
                    case -2: type = "black"; break;
                }
                func = "SetSubmarineColor(\"" + type + "\");";
            }
            break;
        case 0x349:
            {
                std::string type = stack.Pop()->GetString();
                std::string comment = "-- ";
                switch (std::stoi(type)){
                    case 0: comment += "before temple of the ancients,"; break;
                    case 1: comment += "after temple of the ancients"; break;
                    case 2: comment += " after ultimate weapon appears,"; break;
                    case 3: comment += "after mideel"; break;
                    case 4: comment += "after ultimate weapon killed"; break;
                    default: comment += "??"; break;
                }
                func = "SetWorldProgress(" + type + "); "  +comment;
            }
            break;
        case 0x300:
            {
                std::string type = stack.Pop()->GetString();
                std::string comment = "-- ";
                try{
                    // The names come from the model tables of ff7.exe, see WorldModelTable.h.
                    switch (std::stoi(type)){
                        case 0: comment += "Cloud"; break;
                        case 1: comment += "Tifa"; break;
                        case 2: comment += "Cid"; break;
                        case 3: comment += "Highwind"; break;
                        case 4: comment += "Chocobo"; break;
                        case 5: comment += "Tiny Bronco"; break;
                        case 6: comment += "Buggy"; break;
                        case 7: comment += "Cannon"; break;
                        case 8: comment += "Warship"; break;
                        case 9: comment += "Tail"; break;
                        case 10: comment += "Diamond Weapon"; break;
                        case 11: comment += "Ultimate Weapon"; break;
                        case 12: comment += "Condor"; break;
                        case 13: comment += "Submarine"; break;
                        case 14: comment += "Gold Saucer"; break;
                        case 15: comment += "Rocket"; break;
                        case 16: comment += "Rocket Base"; break;
                        case 17: comment += "Gernika"; break;
                        case 18: comment += "Underwater mark"; break;
                        case 19: comment += "Chocobo (2)"; break;
                        case 20: comment += "Midgar cannon"; break;
                        case 21: comment += "Snowpole 1"; break;
                        case 22: comment += "Snowpole 2"; break;
                        case 23: comment += "Snowpole 3"; break;
                        case 24: comment += "Barrier"; break;
                        case 25: comment += "Rock"; break;
                        case 26: comment += "Coral key"; break;
                        case 27: comment += "Sea object"; break;
                        case 28: comment += "Submarine (2)"; break;
                        case 29: comment += "Ruby Weapon"; break;
                        case 30: comment += "Emerald Weapon"; break;
                        default: comment += "??"; break;
                    }
                }
                catch (std::invalid_argument&){}
                func = "LoadModel(" + type + "); " + comment;
            }
            break;
        case 0x307: func = "SetControlLock(" + stack.Pop()->GetString() + ");"; break;
        case 0x30c: func = "EnterVehicle();"; break;
        // Animation, and 0 to play it once.
        case 0x30e: func = Call(stack, "PlayAnimation", 2); break;
        // Message, first line of the choices and last one.
        case 0x326: func = Call(stack, "SetWindowPrompt", 3); break;
        case 0x327: func = "WaitForPromptAcknowledge();"; break;
        case 0x330: func = Call(stack, "SetActiveEntity", 1); break;
        // Waits for the end of the last function that was run in another entity.
        case 0x334: func = "WaitForFunction();"; break;
        // The height of the active entity over the ground, and the speed at which it sinks (the offset
        // loses it each frame of a Wait).
        case 0x30b: func = Call(stack, "SetActiveEntityHeightOffset", 1); break;
        case 0x30a: func = Call(stack, "SetActiveEntitySinkSpeed", 1); break;
        // The height of the active entity, which then doesn't follow the ground, and its vertical speed.
        case 0x34f: func = Call(stack, "SetActiveEntityHeight", 1); break;
        case 0x33a: func = Call(stack, "SetActiveEntityVerticalSpeed", 1); break;
        // The camera: its view, if scripts move it, and how much it turns, tilts and zooms each frame.
        case 0x319: func = Call(stack, "SetCameraView", 1); break;
        case 0x31c: func = Call(stack, "SetCameraMode", 1); break;
        case 0x31f: func = Call(stack, "SetCameraTurnSpeed", 1); break;
        case 0x329: func = Call(stack, "SetCameraTiltSpeed", 1); break;
        case 0x32a: func = Call(stack, "SetCameraZoomSpeed", 1); break;
        case 0x32f: func = Call(stack, "SetCameraAngle", 1); break;
        // An effect on the active entity.
        case 0x34a: func = Call(stack, "PlayEntityEffect", 1); break;
        // Starts and stops an effect that follows the active entity, in a slot.
        case 0x34d: func = Call(stack, "StartEntityTrail", 3); break;
        case 0x34e: func = Call(stack, "StopEntityTrail", 1); break;
        // The light of the active point: near it, it colours the world and the sky.
        case 0x313: func = Call(stack, "SetPointAmbientColor", 3); break;
        case 0x314: func = Call(stack, "SetPointRadius", 2); break;
        case 0x315: func = Call(stack, "SetPointSkyTopColor", 3); break;
        case 0x316: func = Call(stack, "SetPointSkyHorizonColor", 3); break;
        case 0x351: func = Call(stack, "SetMusicVolume", 1); break;
        case 0x352: func = Call(stack, "SetScreenShake", 1); break;
        // Puts the player back where it was saved (after getting off a Chocobo).
        case 0x353: func = "RestorePlayerPosition();"; break;
        // The active entity becomes the one of the player.
        case 0x302: func = "SetPlayerEntity();"; break;
        // Puts the Midgar Zolom in the swamp.
        case 0x320: func = "PlaceZolom();"; break;
        // The active entity stops reacting to the world, in the scenes that carry it away.
        case 0x339: func = "DetachActiveEntity();"; break;
        // The submarine goes up to the surface.
        case 0x33c: func = "SurfaceSubmarine();"; break;
        // The world is loaded again as if it were entered by a record of FIELD.TBL.
        case 0x33d: func = Call(stack, "ReloadWorldMap", 1); break;
        // The time limit of the next battle, in seconds.
        case 0x355: func = Call(stack, "SetBattleParameter", 1); break;
        default: func = "kernel_unknown_" + AddressValue(opcode_).GetString() + "();"; break;
    }
    code_gen->AddOutputLine(func);
}
