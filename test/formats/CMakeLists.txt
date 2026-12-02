# Tests of this folder (see vgears_tests and vgears_installer_tests in test/CMakeLists.txt).
add_subdirectory(field)
add_subdirectory(lgp)
add_subdirectory(model)
add_subdirectory(texture)
add_subdirectory(worldmap)
vgears_tests(
    LZSDataStream.cpp
    FF7Metadata.cpp
)
