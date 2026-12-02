# Tests of this folder (see vgears_tests and vgears_installer_tests in test/CMakeLists.txt).
add_subdirectory(audio)
add_subdirectory(entity)
add_subdirectory(graphics)
add_subdirectory(input)
add_subdirectory(save)
add_subdirectory(ui)
add_subdirectory(xml)
add_subdirectory(config)
add_subdirectory(script)

vgears_tests(
    Application.cpp
)
