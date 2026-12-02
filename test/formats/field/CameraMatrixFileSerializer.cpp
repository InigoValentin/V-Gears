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

#include <boost/test/unit_test.hpp>
#include <OgreException.h>
#include "BinaryData.h"
#include "formats/field/CameraMatrixFile.h"
#include "formats/field/CameraMatrixFileSerializer.h"

namespace{

    using BinaryData::Bytes;

    const size_t CAMERA_SIZE = 0x26;

    // A camera: the 3x3 matrix (16 bit, 4096 is 1, column by column), 2 unused bytes, the position (3 32 bit values),
    // the offset of the screen, and the focal length.
    Bytes Camera(
      const int16_t (&matrix)[9], const int32_t (&position)[3], int16_t offset_x, int16_t offset_y, uint16_t focal
    ){
        Bytes data;
        for (int i = 0; i < 9; ++ i) BinaryData::Put16(data, static_cast<uint16_t>(matrix[i]));
        BinaryData::Put16(data, 0);
        for (int i = 0; i < 3; ++ i) BinaryData::Put32(data, static_cast<uint32_t>(position[i]));
        BinaryData::Put16(data, static_cast<uint16_t>(offset_x));
        BinaryData::Put16(data, static_cast<uint16_t>(offset_y));
        BinaryData::Put16(data, focal);
        return data;
    }

    const int16_t IDENTITY[9] = {4096, 0, 0, 0, 4096, 0, 0, 0, 4096};
    const int32_t ORIGIN[3] = {0, 0, 0};

    void Import(const Bytes& data, VGears::CameraMatrixFile& file){
        VGears::CameraMatrixFileSerializer serializer;
        Ogre::DataStreamPtr stream = BinaryData::Stream(data);
        serializer.ImportCameraMatrixFile(stream, &file);
    }

}

BOOST_AUTO_TEST_CASE(TestCameraSizeIs0x26){
    BOOST_CHECK_EQUAL(Camera(IDENTITY, ORIGIN, 0, 0, 0).size(), CAMERA_SIZE);
}

BOOST_AUTO_TEST_CASE(TestCameraOffsetFocalLengthAndCount){
    VGears::CameraMatrixFile file(nullptr, "camera", 0, "test", true);
    Import(Camera(IDENTITY, ORIGIN, -10, 20, 320), file);
    BOOST_CHECK_EQUAL(file.GetOffset().x, -10);
    BOOST_CHECK_EQUAL(file.GetOffset().y, 20);
    BOOST_CHECK_EQUAL(file.GetCount(), 1u);
    // 2 * atan(width / (2 * focal length)).
    BOOST_CHECK_CLOSE(file.GetFov(320).valueRadians(), 2.0f * std::atan(0.5f), 0.01);
}

BOOST_AUTO_TEST_CASE(TestCameraPositionIsRotatedAndScaled){
    // The position is negated and divided by 128, then rotated by the orientation of the matrix.
    VGears::CameraMatrixFile file(nullptr, "camera", 0, "test", true);
    const int32_t position[3] = {128, -256, 1280};
    Import(Camera(IDENTITY, position, 0, 0, 0), file);
    BOOST_CHECK_CLOSE(file.GetPosition().x, -1.0f, 0.01);
    BOOST_CHECK_CLOSE(file.GetPosition().y, 2.0f, 0.01);
    BOOST_CHECK_CLOSE(file.GetPosition().z, -10.0f, 0.01);
}

BOOST_AUTO_TEST_CASE(TestCameraOrientationFlipsTheYAndZAxes){
    // The identity matrix of the file becomes a rotation of 180 degrees around X: Y and Z are flipped.
    VGears::CameraMatrixFile file(nullptr, "camera", 0, "test", true);
    Import(Camera(IDENTITY, ORIGIN, 0, 0, 0), file);
    const Ogre::Quaternion orientation = file.GetOrientation();
    const Ogre::Vector3 x = orientation * Ogre::Vector3(1, 0, 0);
    const Ogre::Vector3 y = orientation * Ogre::Vector3(0, 1, 0);
    const Ogre::Vector3 z = orientation * Ogre::Vector3(0, 0, 1);
    BOOST_CHECK(x.positionEquals(Ogre::Vector3(1, 0, 0), 0.001f));
    BOOST_CHECK(y.positionEquals(Ogre::Vector3(0, -1, 0), 0.001f));
    BOOST_CHECK(z.positionEquals(Ogre::Vector3(0, 0, -1), 0.001f));
}

BOOST_AUTO_TEST_CASE(TestCameraCountsEveryCameraOfTheData){
    Bytes two = Camera(IDENTITY, ORIGIN, 0, 0, 100);
    const Bytes another = Camera(IDENTITY, ORIGIN, 1, 1, 200);
    two.insert(two.end(), another.begin(), another.end());
    VGears::CameraMatrixFile file(nullptr, "camera", 0, "test", true);
    Import(two, file);
    BOOST_CHECK_EQUAL(file.GetCount(), 2u);
    // The first camera is the one that is read.
    BOOST_CHECK_EQUAL(file.GetOffset().x, 0);
    // A last camera that is cut short counts too, and doesn't read outside the data.
    Bytes cut = two;
    cut.resize(cut.size() - 10);
    VGears::CameraMatrixFile cut_file(nullptr, "camera", 0, "test", true);
    Import(cut, cut_file);
    BOOST_CHECK_EQUAL(cut_file.GetCount(), 2u);
}

BOOST_AUTO_TEST_CASE(TestCameraTooShortIsAnError){
    const Bytes full = Camera(IDENTITY, ORIGIN, 0, 0, 100);
    for (size_t length = 0; length < CAMERA_SIZE; ++ length){
        VGears::CameraMatrixFile file(nullptr, "camera", 0, "test", true);
        BOOST_CHECK_THROW(Import(Bytes(full.begin(), full.begin() + length), file), Ogre::InvalidParametersException);
    }
}
