# Tests of this folder (see vgears_tests and vgears_installer_tests in test/CMakeLists.txt).
vgears_tests(
    File.cpp
    XmlFile.cpp
    LzsFile.cpp
    ManualObject.cpp
    Utilities.cpp
)
vgears_installer_tests(
    DataDirectory.cpp
    OgrePlugins.cpp
)
