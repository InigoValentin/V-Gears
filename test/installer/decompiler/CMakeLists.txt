# Tests of this folder (see vgears_tests and vgears_installer_tests in test/CMakeLists.txt).
add_subdirectory(field)
add_subdirectory(world)
vgears_tests(
    Value.cpp
)
vgears_tests(
    DecompilerBasics.cpp
)
