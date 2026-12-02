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

#include <cstring>
#include <iostream>
#include <OgreException.h>
#include <OgreLogManager.h>
#include "formats/model/AFileSerializer.h"
#include "formats/model/HRCFile.h"

namespace VGears{

    AFileSerializer::AFileSerializer() : Serializer(){}

    AFileSerializer::~AFileSerializer(){}

    template<typename ValueType>void AFileSerializer::ReadVector(
      Ogre::DataStreamPtr &stream, std::vector<ValueType> &dest ,size_t count
   ){
        dest.clear();
        dest.reserve(count);
        for(size_t i(count); i --;){
            ValueType in_tmp;
            readObject(stream, in_tmp);
            dest.push_back(in_tmp);
        }
    }

    void AFileSerializer::ReadFileHeader(Ogre::DataStreamPtr &stream){
        size_t header_size(sizeof(header_));
        // What the file doesn't have is zero.
        memset(&header_, 0, header_size);
        stream->read(&header_, header_size);
        flipFromLittleEndian(&header_, 4, header_size / 4);
    }

    void AFileSerializer::readObject(Ogre::DataStreamPtr &stream, AFile::Frame &dest){
        readObject(stream, dest.root_rotation);
        readObject(stream, dest.root_translation);
        dest.root_translation = dest.root_translation / HRCFile::DOWN_SCALER;
        ReadVector(stream, dest.bone_rotations, header_.bone_count);
    }

    void AFileSerializer::ImportAFile(Ogre::DataStreamPtr &stream, AFile* dest){
        ReadFileHeader(stream);
        if(header_.version != 1){
            OGRE_EXCEPT(
              Ogre::Exception::ERR_INVALIDPARAMS,
              "Animation has unsupported version only version 1 supported",
              "AFileSerializer::importAFile"
            );
        }
        dest->SetBoneCount(header_.bone_count);
        // A frame has the rotation and translation of the root, and a rotation for each bone (3 floats each). The
        // last frame can be cut short, in some original files.
        const size_t frame_count(
          FitCount(stream, header_.frame_count, (2 + static_cast<size_t>(header_.bone_count)) * 3 * 4, true)
        );
        ReadVector(stream, dest->GetFrames(), frame_count);
    }

}
