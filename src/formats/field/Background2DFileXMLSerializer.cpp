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

#include <OgreLogManager.h>
#include <OgreException.h>
#include "formats/field/Background2DFileXMLSerializer.h"

namespace VGears{

    const String Background2DFileXMLSerializer::BLENDING_ALPHA("alpha");

    const String Background2DFileXMLSerializer::BLENDING_ADD("add");

    const String Background2DFileXMLSerializer::BLENDING_SUBTRACT("subtract");

    Background2DFileXMLSerializer::Background2DFileXMLSerializer() :
        XMLSerializer(){
    }

    Background2DFileXMLSerializer::~Background2DFileXMLSerializer(){}

    void Background2DFileXMLSerializer::ReadHeader(TiXmlNode *node){
        if(node == nullptr || node->ValueStr() != "background2d"){
            OGRE_EXCEPT(
              Ogre::Exception::ERR_INVALIDPARAMS,
              "not a valid background2d file, no <background2d> in root",
              "Background2DFileXMLSerializer::readHeader"
            );
        }
    }

    bool Background2DFileXMLSerializer::ReadAttribute(
      TiXmlNode &node, const String &attribute, Blending &dest,
      const Blending &def
    ){
        const String *value(ReadAttribute(node, attribute));
        if (value == nullptr){
            dest = def;
            return false;
        }
        if (*value == BLENDING_ADD){
            dest = B_ADD;
            return true;
        }
        if (*value == BLENDING_ALPHA){
            dest = B_ALPHA;
            return true;
        }
        if (*value == BLENDING_SUBTRACT){
            dest = B_SUBTRACT;
            return true;
        }
        dest = def;
        return false;
    }

    void Background2DFileXMLSerializer::ImportBackground2DFile(
      Ogre::DataStreamPtr &stream, Background2DFile *dest
    ){
        TiXmlDocument document;
        Parse(stream, document);
        TiXmlNode *root_node(document.RootElement());
        ReadHeader(root_node);
        TiXmlNode &node(*root_node);
        String texture_name;
        ReadAttribute(node, "image", texture_name);
        if (texture_name.empty()){
            OGRE_EXCEPT(
              Ogre::Exception::ERR_INVALIDPARAMS,
              "image attribute not set",
              "Background2DFileXMLSerializer::ImportBackground2DFile"
            );
        }
        dest->SetTextureName(texture_name);
        String palette_name;
        ReadAttribute(node, "palette", palette_name, String());
        dest->SetPaletteName(palette_name);
        Ogre::Vector2 clip;
        ReadAttribute(node, "clip", clip, Ogre::Vector2(320, 240));
        dest->SetClip(clip);
        Ogre::Vector4 range;
        ReadAttribute(node, "range", range, Ogre::Vector4(
          -100000, -100000, 100000, 100000
        ));
        dest->SetRange(range);
        Ogre::Vector3 position;
        ReadAttribute(node, "position", position);
        dest->SetPosition(position);
        Ogre::Quaternion orientation;
        ReadAttribute(node, "orientation", orientation);
        dest->SetOrientation(orientation);
        Ogre::Real fov;
        ReadAttribute(node, "fov", fov, Ogre::Real(45));
        dest->SetFov(Ogre::Radian(Ogre::Degree(fov)));
        Ogre::Real depth_scale;
        ReadAttribute(node, "depth_scale", depth_scale, Ogre::Real(1));
        dest->SetDepthScale(depth_scale);
        Ogre::Real focus_height;
        ReadAttribute(node, "focus_height", focus_height, Ogre::Real(0));
        dest->SetFocusHeight(focus_height);
        int scroll_diagonal;
        ReadAttribute(node, "scroll_diagonal", scroll_diagonal, 0);
        dest->SetScrollDiagonal(scroll_diagonal);
        // How the layers 2 and 3 move: X and Y of the layer 2, then of the layer 3.
        Ogre::Vector4 layer_values;
        ReadAttribute(node, "layer_size", layer_values, Ogre::Vector4::ZERO);
        dest->SetLayerSize(layer_values);
        ReadAttribute(node, "layer_scroll", layer_values, Ogre::Vector4::ZERO);
        dest->SetLayerScroll(layer_values);
        ReadAttribute(node, "layer_parallax", layer_values, Ogre::Vector4(1, 1, 1, 1));
        dest->SetLayerParallax(layer_values);
        ReadVector(node, "tile", dest->GetTiles());
    }


    void Background2DFileXMLSerializer::readObject(TiXmlNode& node, Tile& dest){
        ReadAttribute(node, "width", dest.width);
        ReadAttribute(node, "height", dest.height);
        ReadAttribute(node, "destination", dest.destination);
        ReadAttribute(node, "uv", dest.uv);
        ReadAttribute(node, "depth", dest.depth);
        ReadAttribute(node, "blending", dest.blending, B_ALPHA);
        ReadAttribute(node, "area", dest.area, 0);
        ReadAttribute(node, "state", dest.state, 0);
        ReadAttribute(node, "layer", dest.layer, 0);
        ReadMap(node, "animation", "name", dest.animations);
    }

    void Background2DFileXMLSerializer::readObject(
      TiXmlNode& node, Animation& dest
    ){
        ReadAttribute(node, "length", dest.length);
        ReadVector(node, "keyframe", dest.key_frames);
    }

    void Background2DFileXMLSerializer::readObject(
      TiXmlNode& node, KeyFrame& dest
    ){
        ReadAttribute(node, "time", dest.time);
        ReadAttribute(node, "uv", dest.uv);
    }

}
