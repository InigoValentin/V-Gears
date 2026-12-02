# Tests of this folder (see vgears_tests and vgears_installer_tests in test/CMakeLists.txt).
vgears_tests(
    WorldDisassembler.cpp
)
add_subdirectory(instruction)
vgears_tests(
    WorldScripts.cpp
)
