# Install rules for everything but the executables (those are in src/), and the CPack configuration.
#
# The directories are set in InstallDirs.cmake. To make the packages, from the build directory:
#   cmake --build . && cpack            Linux: .deb and .tar.gz. Windows and macOS: .zip.
#   cpack -G TGZ                        Only one of them.
# To install without a package:
#   cmake --install . --prefix /usr/local

# Data template. It's copied to the data directory of each user, where the data installer adds the game data.
install(
    DIRECTORY ${CMAKE_SOURCE_DIR}/data/
    DESTINATION ${VGEARS_INSTALL_TEMPLATEDIR}
    # Ogre plugins are found in the system or next to the executable, never in the template.
    PATTERN "*.so" EXCLUDE
    PATTERN "*.so.*" EXCLUDE
    PATTERN "*.dll" EXCLUDE
    PATTERN "*.dylib" EXCLUDE
)

# Documentation for players. The developer guides (build, style, code notes) are left out.
install(
    FILES
        ${CMAKE_SOURCE_DIR}/README.md
        ${CMAKE_SOURCE_DIR}/COPYING.txt
        ${CMAKE_SOURCE_DIR}/doc/AUTHORS.md
        ${CMAKE_SOURCE_DIR}/doc/HISTORY.md
        ${CMAKE_SOURCE_DIR}/doc/INSTALL_DATA.md
        ${CMAKE_SOURCE_DIR}/doc/RUN.md
    DESTINATION ${VGEARS_INSTALL_DOCDIR}
)

# Licenses of the third-party software. The notices are in THIRD_PARTY_LICENSES.md, and the texts in licenses/.
install(FILES ${CMAKE_SOURCE_DIR}/THIRD_PARTY_LICENSES.md DESTINATION ${VGEARS_INSTALL_DOCDIR})

# Windows: the executables need DLLs, the Ogre plugins and the Qt platform plugin next to them (see
# WindowsDeploy.cmake, which copies them to the build directory after each build). The packages include them, with the
# licenses of the libraries they come from. Build everything before running cpack or cmake --install.
if(WIN32)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(_vgears_bin_dir "${CMAKE_BINARY_DIR}/bin_debug")
    else()
        set(_vgears_bin_dir "${CMAKE_BINARY_DIR}/bin")
    endif()
    # The DLLs and the platform plugin (platforms/qwindows.dll) are copied in the same layout.
    install(
        DIRECTORY ${_vgears_bin_dir}/
        DESTINATION ${VGEARS_INSTALL_BINDIR}
        FILES_MATCHING PATTERN "*.dll"
    )
    install(DIRECTORY ${CMAKE_SOURCE_DIR}/licenses/windows/ DESTINATION licenses)
    # The package is useless without them: stop at install time, not when a user runs it.
    install(CODE "
        foreach(_required OgreMain.dll RenderSystem_GL.dll Codec_STBI.dll platforms/qwindows.dll)
            if(NOT EXISTS \"${_vgears_bin_dir}/\${_required}\")
                message(FATAL_ERROR \"Missing ${_vgears_bin_dir}/\${_required}: build v-gears and v-gears-installer \\
before packaging, and leave VGEARS_DEPLOY_DLLS on.\")
            endif()
        endforeach()
    ")
endif()

# Desktop integration. The icon names must match the Icon key of the desktop files, and the installer's desktop file
# name must match QApplication::setDesktopFileName so the shell shows the right icon for its window.
if(UNIX AND NOT APPLE)
    set(_vgears_desktop_files ${CMAKE_SOURCE_DIR}/v-gears.desktop)
    set(_vgears_icon_names v-gears)
    if(BUILD_INSTALLER)
        list(APPEND _vgears_desktop_files ${CMAKE_SOURCE_DIR}/v-gears-installer.desktop)
        list(APPEND _vgears_icon_names v-gears-installer)
    endif()
    install(FILES ${_vgears_desktop_files} DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
    # Every size made by logo/generate.sh, in the hicolor theme. pixmaps is for the older desktops: 48 pixels.
    foreach(_name IN LISTS _vgears_icon_names)
        foreach(_size 16 22 24 32 48 64 128 256 512)
            install(
                FILES ${CMAKE_SOURCE_DIR}/logo/icons/${_size}x${_size}/${_name}.png
                DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/${_size}x${_size}/apps
            )
        endforeach()
        install(FILES ${CMAKE_SOURCE_DIR}/logo/icons/48x48/${_name}.png DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/pixmaps)
    endforeach()
endif()

# Packages.
set(CPACK_PACKAGE_NAME "v-gears")
set(CPACK_PACKAGE_VENDOR "The V-Gears Team")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A free Final Fantasy VII engine")
set(CPACK_PACKAGE_DESCRIPTION
    "V-Gears is a free implementation of the Final Fantasy VII engine. It doesn't include any data of the original \
game: the V-Gears installer extracts it from your own copy of the PC version.")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://v-gears.inigovalentin.com")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "V-Gears")
set(CPACK_PACKAGE_EXECUTABLES "v-gears" "V-Gears" "v-gears-installer" "V-Gears Installer")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/COPYING.txt")
set(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README.md")
set(CPACK_STRIP_FILES ON)
set(CPACK_PACKAGE_CHECKSUM SHA256)
# MinGW leaves CMAKE_SYSTEM_PROCESSOR empty in some setups: use the host's, or the pointer size.
set(_vgears_arch "${CMAKE_SYSTEM_PROCESSOR}")
if(NOT _vgears_arch)
    set(_vgears_arch "${CMAKE_HOST_SYSTEM_PROCESSOR}")
endif()
if(NOT _vgears_arch)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(_vgears_arch "x86_64")
    else()
        set(_vgears_arch "x86")
    endif()
endif()
string(REPLACE "AMD64" "x86_64" _vgears_arch "${_vgears_arch}")
set(CPACK_PACKAGE_FILE_NAME "v-gears-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${_vgears_arch}")
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    string(APPEND CPACK_PACKAGE_FILE_NAME "-debug")
endif()

if(WIN32 OR APPLE)
    set(CPACK_GENERATOR "ZIP")
    # The ZIP has a top-level folder, so it can be extracted anywhere.
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
else()
    set(CPACK_GENERATOR "DEB;TGZ")
    # The tarball has the prefix layout (bin/, share/...) in a top-level folder, so it can be extracted anywhere and
    # run from there. The .deb installs to /usr, the default of the DEB generator.
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
endif()

# Debian package.
set(VGEARS_PACKAGE_MAINTAINER "Iñigo Valentin <i@inigovalentin.com>" CACHE STRING "Maintainer of the packages")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${VGEARS_PACKAGE_MAINTAINER}")
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
set(CPACK_DEBIAN_PACKAGE_SECTION "games")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
# The dependencies are taken from the libraries the executables link. The Ogre plugins come in the same package as
# libOgreMain.
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# The installer uses them to convert the music and the videos.
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "ffmpeg, timidity")

include(CPack)
