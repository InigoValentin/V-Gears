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

#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <OgreCodec.h>
#include <OgreImageCodec.h>
#include <fstream>
#include <sstream>
#include <tinyxml.h>
#include "BinaryData.h"
#include "EngineHost.h"
#include "ImageCodec.h"
#include "TestLog.h"
#include "installer/extractors/FieldBackgroundInstaller.h"

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerBlendingNames){
    BOOST_CHECK_EQUAL(FieldBackgroundInstaller::BlendingName(0), "alpha");
    BOOST_CHECK_EQUAL(FieldBackgroundInstaller::BlendingName(1), "add");
    BOOST_CHECK_EQUAL(FieldBackgroundInstaller::BlendingName(2), "subtract");
    BOOST_CHECK_EQUAL(FieldBackgroundInstaller::BlendingName(3), "add");
    BOOST_CHECK_EQUAL(FieldBackgroundInstaller::BlendingName(4), "unknown");
    BOOST_CHECK_EQUAL(FieldBackgroundInstaller::BlendingName(-1), "unknown");
}

namespace{

    using BinaryData::Bytes;

    // Stands for the PNG codec of Ogre, which is a plugin: it "encodes" every image as the text PNG.
    class FakePngCodec : public Ogre::ImageCodec{

        public:

            FakePngCodec(){Ogre::Codec::registerCodec(this);}

            ~FakePngCodec(){Ogre::Codec::unregisterCodec(this);}

            Ogre::String getType() const override{return "png";}

            Ogre::DataStreamPtr encode(const Ogre::Any&) const override{
                const std::string text = "PNG";
                Ogre::MemoryDataStream* out = new Ogre::MemoryDataStream(text.size());
                std::memcpy(out->getPtr(), text.data(), text.size());
                return Ogre::DataStreamPtr(out);
            }

            void encodeToFile(const Ogre::Any&, const Ogre::String& output) const override{
                std::ofstream file(output.c_str(), std::ios::binary);
                file << "PNG";
            }

            Ogre::String magicNumberToFileExt(const char*, size_t) const override{return "png";}
    };

    // A field with a background of one sprite, a palette, a camera and the range of the camera.
    struct Field{

        boost::filesystem::path dir;
        VGears::FLevelFilePtr field;
        VGears::BackgroundFilePtr background;
        VGears::PaletteFilePtr palette;
        explicit Field(bool indexed){
            TestLog::Ensure();
            // Only one codec can be registered for a type, and it is kept until the end of the program. The real one is used
            // if it is on this machine, because the other tests that write images need it.
            EngineHost::Get();
            if (!ImageCodec::Load()){
                static FakePngCodec codec;
            }
            dir = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path();
            boost::filesystem::create_directories(dir / FieldData::MAPS_DIR / "f");
            field = VGears::FLevelFilePtr(new VGears::FLevelFile(nullptr, "f", 0, "test", true));
            background = VGears::BackgroundFilePtr(new VGears::BackgroundFile(nullptr, "bg", 0, "test", true));
            palette = VGears::PaletteFilePtr(new VGears::PaletteFile(nullptr, "pal", 0, "test", true));
            VGears::PaletteFile::Page page(256, Ogre::ColourValue(1.0f, 0.0f, 0.5f, 1.0f));
            palette->GetPages().push_back(page);
            VGears::BackgroundFile::Page& data = background->GetPages()[0];
            data.enabled = true;
            data.value_size = indexed ? 1 : 2;
            if (indexed) data.data.assign(VGears::BackgroundFile::PAGE_DATA_SIZE, 1);
            else data.colors.assign(VGears::BackgroundFile::PAGE_DATA_SIZE, Ogre::ColourValue(0, 1, 0, 1));
            VGears::BackgroundFile::Layer& layer = background->GetLayers()[0];
            layer.enabled = true;
            VGears::BackgroundFile::SpriteData sprite;
            std::memset(&sprite, 0, sizeof(sprite));
            sprite.dst.x = 10; sprite.dst.y = -20;
            sprite.src.x = 32; sprite.src.y = 64;
            sprite.width = 16; sprite.height = 16;
            sprite.depth = 4096;
            sprite.blending = 3;
            sprite.animation_id = 2; sprite.animation_frame = 1;
            sprite.data_page = 0;
            sprite.palette_page = 0;
            layer.sprites.push_back(sprite);
            field->SetBackground(background);
            field->SetPalette(palette);
            VGears::CameraMatrixFilePtr camera(new VGears::CameraMatrixFile(nullptr, "cam", 0, "test", true));
            camera->SetMatrix(Ogre::Matrix3::IDENTITY);
            camera->SetPosition(Ogre::Vector3(10, 20, 30));
            camera->SetFocalLength(240.0f);
            field->SetCameraMatrix(camera);
            VGears::TriggersFilePtr triggers(new VGears::TriggersFile(nullptr, "t", 0, "test", true));
            Bytes range(12, 0);
            BinaryData::Put16(range, static_cast<uint16_t>(-100)); BinaryData::Put16(range, 50);
            BinaryData::Put16(range, 200); BinaryData::Put16(range, 300);
            // The flags of the layers, then the size, scroll and parallax of the layers 2 and 3.
            range.insert(range.end(), 4, 0);
            for (int value : {1024, 512, 384, 256, -384, 0, 16, 0, 0, 256, 0, 32})
                BinaryData::Put16(range, static_cast<uint16_t>(value));
            VGears::TriggerFileSerializer serializer;
            Ogre::DataStreamPtr stream = BinaryData::Stream(range);
            serializer.ImportTriggerFile(stream, triggers.getPointer());
            field->SetTriggers(triggers);
        }

        ~Field(){boost::filesystem::remove_all(dir);}

        void Install(const FieldDecompiler::DecompiledScript& script = FieldDecompiler::DecompiledScript(), float scale = 1.0f){
            FieldBackgroundInstaller(dir.string()).Install(field, script, scale);
        }

        boost::filesystem::path Path(const std::string& file) const{return dir / FieldData::MAPS_DIR / "f" / file;}

        std::unique_ptr<TiXmlDocument> Load(){
            std::unique_ptr<TiXmlDocument> doc(new TiXmlDocument(Path("bg.xml").string()));
            BOOST_REQUIRE(doc->LoadFile());
            return doc;
        }
    };

    std::string Attr(TiXmlElement* e, const std::string& name){
        const std::string* value = e->Attribute(name);
        return value == nullptr ? "<none>" : *value;
    }

}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerWritesTheImageAndTheCamera){
    Field f(false);
    f.Install();
    BOOST_CHECK(boost::filesystem::exists(f.Path("tiles.png")));
    std::unique_ptr<TiXmlDocument> doc = f.Load();
    TiXmlElement* root = doc->RootElement();
    BOOST_CHECK_EQUAL(root->ValueStr(), "background2d");
    BOOST_CHECK_EQUAL(Attr(root, "image"), "f/tiles.png");
    BOOST_CHECK_EQUAL(Attr(root, "position"), "10 20 30");
    // The range is multiplied by 3 (the field is shown 3 times bigger), and so is the clip area, 320x240.
    BOOST_CHECK_EQUAL(Attr(root, "range"), "-300 150 600 900");
    BOOST_CHECK_EQUAL(Attr(root, "clip"), "960 720");
    // 2 * atan(240 / (2 * 240)) is 53.13 degrees.
    BOOST_CHECK(Attr(root, "fov").find("53.1") == 0);
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerWritesHowTheLayersMove){
    Field f(false);
    f.Install();
    std::unique_ptr<TiXmlDocument> doc = f.Load();
    TiXmlElement* root = doc->RootElement();
    // The sizes are in pixels of the virtual screen (3 times bigger), the scroll too (it was in
    // sixteenths of a pixel) and the parallax is 1 for 256.
    BOOST_CHECK_EQUAL(Attr(root, "layer_size"), "3072 1536 1152 768");
    BOOST_CHECK_EQUAL(Attr(root, "layer_scroll"), "-72 0 3 0");
    BOOST_CHECK_EQUAL(Attr(root, "layer_parallax"), "0 1 0 0.125");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerScalesThePositionOfTheCamera){
    Field f(false);
    f.Install(FieldDecompiler::DecompiledScript(), 2.0f);
    BOOST_CHECK_EQUAL(Attr(f.Load()->RootElement(), "position"), "5 10 15");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerWritesATileForEachSprite){
    Field f(false);
    f.Install();
    std::unique_ptr<TiXmlDocument> doc = f.Load();
    TiXmlElement* tile = doc->RootElement()->FirstChildElement("tile");
    BOOST_REQUIRE(tile != nullptr);
    // Positions and sizes are multiplied by 3.
    BOOST_CHECK_EQUAL(Attr(tile, "destination"), "30 -60");
    BOOST_CHECK_EQUAL(Attr(tile, "width"), "48");
    BOOST_CHECK_EQUAL(Attr(tile, "height"), "48");
    // The sprites are packed in a new image of 1024x1024 and the coordinates of the texture are in the range 0 to 1:
    // the first sprite of 16x16 is at the corner of the image.
    BOOST_CHECK_EQUAL(Attr(tile, "uv"), "0 0 0.015625 0.015625");
    BOOST_CHECK_EQUAL(Attr(tile, "layer"), "0");
    BOOST_CHECK_EQUAL(Attr(tile, "blending"), "add");
    // Type 3 only adds a quarter of the color.
    BOOST_CHECK_EQUAL(Attr(tile, "intensity"), "0.25");
    // The first layer has no animation groups (a tile of it alone in a group would blink).
    BOOST_CHECK(tile->Attribute("area") == nullptr);
    BOOST_CHECK(tile->Attribute("state") == nullptr);
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerWritesTheGroupOfTheTilesOfTheOtherLayers){
    Field f(false);
    VGears::BackgroundFile::Layer& layer = f.background->GetLayers()[1];
    layer.enabled = true;
    layer.sprites.push_back(f.background->GetLayers()[0].sprites[0]);
    f.background->GetLayers()[0].sprites.clear();
    f.Install();
    std::unique_ptr<TiXmlDocument> doc = f.Load();
    TiXmlElement* tile = doc->RootElement()->FirstChildElement("tile");
    BOOST_REQUIRE(tile != nullptr);
    BOOST_CHECK_EQUAL(Attr(tile, "layer"), "1");
    BOOST_CHECK_EQUAL(Attr(tile, "area"), "2");
    BOOST_CHECK_EQUAL(Attr(tile, "state"), "1");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerDepthIsScaledOnlyForTheNearTiles){
    // 4096 / 32 = 128 is a background (127 and up): it only keeps the order, so it is not scaled.
    Field far(false);
    far.Install(FieldDecompiler::DecompiledScript(), 2.0f);
    BOOST_CHECK_EQUAL(Attr(far.Load()->RootElement()->FirstChildElement("tile"), "depth"), "128");
    Field near(false);
    near.background->GetLayers()[0].sprites[0].depth = 640;     // 640 / 32 = 20, divided by the scale.
    near.Install(FieldDecompiler::DecompiledScript(), 2.0f);
    BOOST_CHECK_EQUAL(Attr(near.Load()->RootElement()->FirstChildElement("tile"), "depth"), "10");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerSpritesWithoutAnimationHaveNoArea){
    Field f(false);
    f.background->GetLayers()[0].sprites[0].animation_id = 0;
    f.background->GetLayers()[0].sprites[0].blending = 0;
    f.Install();
    std::unique_ptr<TiXmlDocument> doc = f.Load();
    TiXmlElement* tile = doc->RootElement()->FirstChildElement("tile");
    BOOST_CHECK_EQUAL(Attr(tile, "area"), "<none>");
    BOOST_CHECK_EQUAL(Attr(tile, "intensity"), "<none>");
    BOOST_CHECK_EQUAL(Attr(tile, "blending"), "alpha");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerWritesThePaletteOnlyIfAScriptChangesIt){
    Field none(true);
    none.Install();
    BOOST_CHECK(!boost::filesystem::exists(none.Path("palette.bin")));
    BOOST_CHECK_EQUAL(Attr(none.Load()->RootElement(), "palette"), "<none>");
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerPaletteFile){
    Field f(true);
    FieldDecompiler::DecompiledScript script;
    script.palette_pages.insert(0);
    f.Install(script);
    std::unique_ptr<TiXmlDocument> doc = f.Load();
    BOOST_CHECK_EQUAL(Attr(doc->RootElement(), "palette"), "f/palette.bin");
    std::ifstream in(f.Path("palette.bin").string().c_str(), std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    BOOST_REQUIRE(data.size() > 8);
    BOOST_CHECK_EQUAL(data.substr(0, 4), "VGPL");
    // 1 page of 256 colors.
    BOOST_CHECK_EQUAL(static_cast<unsigned char>(data[4]), 1);
    BOOST_CHECK_EQUAL(static_cast<unsigned char>(data[6]) | (static_cast<unsigned char>(data[7]) << 8), 256);
    // The first color is (1, 0, 0.5) with alpha: 31 red, 16 blue: 31 | (16 << 10) | 0x8000.
    const unsigned color = static_cast<unsigned char>(data[8]) | (static_cast<unsigned char>(data[9]) << 8);
    BOOST_CHECK_EQUAL(color, 31u | (16u << 10) | 0x8000u);
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerPaletteOfPagesThatTheScriptDoesNotChangeIsNotWritten){
    Field f(true);
    FieldDecompiler::DecompiledScript script;
    script.palette_pages.insert(5);
    f.Install(script);
    BOOST_CHECK(!boost::filesystem::exists(f.Path("palette.bin")));
    // Unless the script changes them with values that are not known: then every page counts.
    Field dynamic(true);
    FieldDecompiler::DecompiledScript any;
    any.palette_pages_dynamic = true;
    dynamic.Install(any);
    BOOST_CHECK(boost::filesystem::exists(dynamic.Path("palette.bin")));
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundFillerGreenOfTheFirstLayerIsTransparent){
    Field f(true);
    // The pixels of the sprite use the entry 1: the green of the filler.
    VGears::PaletteFile::Page& page = f.palette->GetPages()[0];
    page[1] = Ogre::ColourValue(6.0f / 31.0f, 1.0f, 0.0f, 0.0f);
    std::unique_ptr<Ogre::Image> image(f.background->CreateImage(f.palette));
    BOOST_CHECK_EQUAL(image->getColourAt(0, 0, 0).a, 0.0f);
    // Any other green is part of the picture.
    page[1] = Ogre::ColourValue(0.0f, 1.0f, 0.0f, 0.0f);
    image.reset(f.background->CreateImage(f.palette));
    BOOST_CHECK_EQUAL(image->getColourAt(0, 0, 0).a, 1.0f);
}

BOOST_AUTO_TEST_CASE(TestFieldBackgroundInstallerWritesTheFarTilesFirst){
    Field f(false);
    std::vector<VGears::BackgroundFile::SpriteData>& sprites = f.background->GetLayers()[0].sprites;
    // A nearer sprite that comes first on the screen.
    VGears::BackgroundFile::SpriteData near_sprite = sprites[0];
    near_sprite.dst.y = -100;
    near_sprite.depth = 320;
    sprites.push_back(near_sprite);
    f.Install();
    std::unique_ptr<TiXmlDocument> doc = f.Load();
    TiXmlElement* tile = doc->RootElement()->FirstChildElement("tile");
    BOOST_REQUIRE(tile != nullptr);
    BOOST_CHECK_EQUAL(Attr(tile, "destination"), "30 -60");
    tile = tile->NextSiblingElement("tile");
    BOOST_REQUIRE(tile != nullptr);
    BOOST_CHECK_EQUAL(Attr(tile, "destination"), "30 -300");
}
