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

#include "formats/model/PFileSerializer.h"
#include <OgreLogManager.h>
#include <cstring>

namespace VGears{

    PFileSerializer::PFileSerializer() : Serializer(){}

    PFileSerializer::~PFileSerializer(){}

    template<typename ValueType> void PFileSerializer::ReadVector(
      Ogre::DataStreamPtr &stream, std::vector<ValueType> &dest, size_t count
    ){
        dest.clear();
        dest.reserve(count);
        for (size_t i(count); i --;){
            ValueType in_tmp;
            readObject(stream, in_tmp);
            dest.push_back(in_tmp);
        }
    }

    void PFileSerializer::ReadFileHeader(Ogre::DataStreamPtr &stream){
        size_t header_size(sizeof(header_));
        // What the file doesn't have is zero.
        memset(&header_, 0, header_size);
        stream->read(&header_, header_size);
        flipFromLittleEndian(&header_, 4, header_size / 4);
    }

    void PFileSerializer::readObject(
      Ogre::DataStreamPtr &stream, Edge &dest
    ){
        readShorts(stream, dest.index, 2);
        Ogre::Log::Stream log(Ogre::LogManager::getSingleton().stream());
    }

    void PFileSerializer::readObject(Ogre::DataStreamPtr &stream, Colour &dest){
        uint32 colour(0);
        ReadUInt32(stream, colour);
        dest.setAsARGB(colour);
    }

    void PFileSerializer::readObject(
      Ogre::DataStreamPtr &stream , PolygonDefinition &dest
    ){
        size_t definition_size(sizeof(dest));
        stream->read(&dest, definition_size);
        flipFromLittleEndian(&dest, 2, definition_size / 2);
    }

    void PFileSerializer::readObject(Ogre::DataStreamPtr &stream, Group &dest){
        size_t definition_size(sizeof(dest));
        stream->read(&dest, definition_size);
        flipFromLittleEndian(&dest, 4, definition_size / 4);
    }

    void PFileSerializer::readObject(
      Ogre::DataStreamPtr &stream, BBoxEntry &dest
    ){
        readInts(stream, &(dest.unknown), 1);
        readObject(stream, dest.bbox);
    }

    void PFileSerializer::ImportPFile(Ogre::DataStreamPtr &stream, PFile* dest){
        ReadFileHeader(stream);
        // The counts come from the file: each list is limited to what the rest of the data can hold, so a damaged
        // file can't make it reserve gigabytes. The sizes are the ones of each object in the stream.
        ReadVector(stream, dest->GetVertices(), FitCount(stream, header_.num_vertices, 12));
        ReadVector(stream, dest->GetNormals(), FitCount(stream, header_.num_normals, 12));
        ReadVector(stream, dest->GetUnknown1(), FitCount(stream, header_.num_unknown1, 12));
        ReadVector(
          stream, dest->GetTextureCoordinates(), FitCount(stream, header_.num_texture_coordinates, 8)
        );
        ReadVector(stream, dest->GetVertexColors(), FitCount(stream, header_.num_vertex_colors, 4));
        ReadVector(stream, dest->GetPolygonColors(), FitCount(stream, header_.num_polygons, 4));
        ReadVector(stream, dest->GetEdges(), FitCount(stream, header_.num_edges, 4));
        ReadVector(
          stream, dest->GetPolygonDefinitions(), FitCount(stream, header_.num_polygons, sizeof(PolygonDefinition))
        );
        SkipBytes(stream, static_cast<size_t>(header_.num_materials) * sizeof(MaterialInformation));
        ReadVector(stream, dest->GetGroups(), FitCount(stream, header_.num_groups, sizeof(Group)));
        ReadVector(stream, dest->GetBBoxes(), FitCount(stream, header_.num_bboxes, 4 + 24));
    }

}
