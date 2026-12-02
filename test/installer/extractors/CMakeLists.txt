# Tests of this folder (see vgears_tests and vgears_installer_tests in test/CMakeLists.txt).
vgears_tests(
    FieldData.cpp
    FieldTextWriter.cpp
    KernelData.cpp
    SfxDump.cpp
    WindowFonts.cpp
    WorldData.cpp
)
vgears_installer_tests(
    MovieCamera.cpp
    TutorialConverter.cpp
)
