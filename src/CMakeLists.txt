# Find Ogre module.
# Auto-detect common OGRE install locations if the user didn't provide one.
# TODO: Add candidates for other platforms.
if(NOT DEFINED OGRE_ROOT)
    set(_OGRE_CANDIDATES
        "/usr/lib/x86_64-linux-gnu/OGRE"
        "/usr/lib/OGRE"
        "/usr/local/lib/OGRE"
        "/usr/share/OGRE"
    )
    foreach(_cand IN LISTS _OGRE_CANDIDATES)
        if(EXISTS "${_cand}")
            # If the candidate points to an include directory like
            # /usr/include/OGRE,set OGRE_ROOT to the system root (two
            # directories up) so later searches for modules/libraries find it.
            if(_cand MATCHES "/include/OGRE$" OR _cand MATCHES ".*/OGRE$")
                get_filename_component(_p "${_cand}" DIRECTORY)
                get_filename_component(_p2 "${_p}" DIRECTORY)
                set(OGRE_ROOT "${_p2}")
            else()
                set(OGRE_ROOT "${_cand}")
            endif()
            message(STATUS "Auto-detected OGRE_ROOT=${OGRE_ROOT}")
            break()
        endif()
    endforeach()
endif()



# Explicitly search for other common libraries if CMake find modules failed.
if(NOT OIS_LIBRARIES)
    find_library(_ois_lib NAMES OIS OIS-1.3.0 libOIS-1.3.0 libOIS HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_ois_lib)
        set(OIS_LIBRARIES ${_ois_lib})
        message(STATUS "Found OIS library: ${_ois_lib}")
    endif()
endif()

# Option: control whether deterministic filesystem fallbacks are allowed.
# When ON (default), CMake will try SONAME/`/usr/lib` fallbacks and inject
# generic `-lboost_*` flags as a last resort to improve out-of-tree builds on
# systems without proper dev packages. Set to OFF to require proper find_package
# results or user-supplied hints (preferred for packaging/CI).
option(USE_DETERMINISTIC_FALLBACKS "Enable deterministic filesystem fallbacks for library detection (SONAME and /usr/lib path appends). Toggle off to require proper dev packages or OGRE_ROOT." ON)


if(NOT TinyXML_LIBRARIES)
    find_library(_tinyxml_lib NAMES tinyxml libtinyxml TinyXML TiXml libtinyxml2 tinyxml2 libtinyxml2 HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_tinyxml_lib)
        set(TinyXML_LIBRARIES ${_tinyxml_lib})
        message(STATUS "Found TinyXML library: ${_tinyxml_lib}")
    endif()
endif()

if(NOT OPENAL_LIBRARY)
    find_library(_openal_lib NAMES openal libopenal OpenAL openal32 libopenal.so.1 HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_openal_lib)
        set(OPENAL_LIBRARY ${_openal_lib})
        message(STATUS "Fallback: Found OpenAL library: ${_openal_lib}")
    endif()
endif()

if(NOT OGGVORBIS_LIBRARIES)
    set(_ov)
    find_library(_vorbisfile_lib NAMES vorbisfile libvorbisfile libvorbisfile.so vorbisfile.so HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    find_library(_vorbis_lib NAMES vorbis libvorbis libvorbis.so vorbis.so HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    find_library(_ogg_lib NAMES ogg libogg libogg.so ogg.so HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_vorbisfile_lib)
        list(APPEND _ov ${_vorbisfile_lib})
    endif()
    if(_vorbis_lib)
        list(APPEND _ov ${_vorbis_lib})
    endif()
    if(_ogg_lib)
        list(APPEND _ov ${_ogg_lib})
    endif()
    if(_ov)
        set(OGGVORBIS_LIBRARIES ${_ov})
        message(STATUS "Found Ogg/Vorbis libraries: ${_ov}")
    endif()
endif()

# Try to find additional OGRE components if they are present as system libs
foreach(_comp IN ITEMS OgreOverlay OgreBites OgreRTShaderSystem OgreProperty OgrePaging OgreVolume)
    find_library(_comp_lib NAMES ${_comp} lib${_comp} ${_comp}.so HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib ${OGRE_ROOT}/lib)
    if(_comp_lib)
        list(APPEND OGRE_LIBRARIES ${_comp_lib})
        message(STATUS "Found OGRE component ${_comp}: ${_comp_lib}")
    endif()
endforeach()

# Remove any duplicate entries that may have been appended by fallbacks
list(REMOVE_DUPLICATES OGRE_LIBRARIES)

# Try pkg-config to find OGRE (if available on the system)
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(_ogre_pkgs QUIET OGRE)
    if(_ogre_pkgs_FOUND)
        if(_ogre_pkgs.prefix)
            if(NOT DEFINED OGRE_ROOT)
                set(OGRE_ROOT "${_ogre_pkgs.prefix}")
            endif()
            message(STATUS "Found OGRE via pkg-config, OGRE_ROOT=${OGRE_ROOT}")
            # If pkg-config gives a prefix, try to set CMake module path.
            set(_candidate_cm_path "${_ogre_pkgs.prefix}/CMake")
            if(EXISTS "${_candidate_cm_path}")
                set(OGRE_CMAKE_MODULE_PATH "${_candidate_cm_path}")
            else()
                set(_candidate_cm_path "${_ogre_pkgs.prefix}/cmake")
                if(EXISTS "${_candidate_cm_path}")
                    set(OGRE_CMAKE_MODULE_PATH "${_candidate_cm_path}")
                endif()
            endif()
        endif()
        # Export include dirs and libraries from pkg-config for later usage
        set(OGRE_INCLUDE_DIRS ${_ogre_pkgs_INCLUDE_DIRS})
        # Convert pkg-config library flags (e.g. "-L.. -lOgreMain -lOgreBites")
        # into a CMake list so target_link_libraries handles them correctly.
        string(REPLACE " " ";" _pkg_libs_list "${_ogre_pkgs_LIBRARIES}")
        list(APPEND OGRE_LIBRARIES ${_pkg_libs_list})
        set(OGRE_PKG_FOUND TRUE)
    endif()
endif()

# If OGRE_ROOT is not still yet, try locating Ogre headers or the OgreMain
# library directly
if(NOT DEFINED OGRE_ROOT)
    find_path(_ogre_header Ogre.h HINTS /usr/include/OGRE /usr/include /usr/local/include)
    if(_ogre_header)
        # If header was found in /usr/include/OGRE, set OGRE_ROOT to /usr
        get_filename_component(_hdr_dir "${_ogre_header}" DIRECTORY)
        if(_hdr_dir MATCHES "/include/OGRE$" OR _hdr_dir MATCHES ".*/OGRE$")
            get_filename_component(_p "${_hdr_dir}" DIRECTORY)
            get_filename_component(_p2 "${_p}" DIRECTORY)
            set(OGRE_ROOT "${_p2}")
        else()
            # header found in include root; set OGRE_ROOT to parent
            get_filename_component(_p "${_hdr_dir}" DIRECTORY)
            set(OGRE_ROOT "${_p}")
        endif()
        message(STATUS "Found Ogre header at ${_ogre_header}; setting OGRE_ROOT=${OGRE_ROOT}")
    endif()
endif()

# If OGRE_ROOT is not still yet, try locating Ogre headers or the OgreMain
# library directly
if(NOT DEFINED OGRE_ROOT)
    find_library(_ogre_lib OgreMain HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_ogre_lib)
        get_filename_component(_lib_dir "${_ogre_lib}" DIRECTORY)
        # set OGRE_ROOT two levels up if libs are in /usr/lib/x86_64-linux-gnu
        get_filename_component(_p "${_lib_dir}" DIRECTORY)
        get_filename_component(_p2 "${_p}" DIRECTORY)
        set(OGRE_ROOT "${_p2}")
        message(STATUS "Found Ogre library ${_ogre_lib}; setting OGRE_ROOT=${OGRE_ROOT}")
    endif()
endif()
set(CMAKE_FRAMEWORK_PATH
    ${CMAKE_FRAMEWORK_PATH}
    ${CMAKE_SOURCE_DIR}/OgreSDK/lib/macosx/Release
    ${CMAKE_SOURCE_DIR}/OgreSDK/lib/macosx/Debug
)
set(OGRE_FRAMEWORK_INCLUDES ${CMAKE_SOURCE_DIR}/OgreSDK/include)
find_path(OGRE_CMAKE_MODULE_PATH FindOGRE.cmake
    HINTS
    "$ENV{OGRE_HOME}/CMake/"
    "/usr/lib/x86_64-linux-gnu/OGRE/cmake"
    "/usr/lib/x86_64-linux-gnu/OGRE"
    "/usr/local/lib/OGRE/cmake"
    "/usr/lib/OGRE/cmake"
    "/usr/share/OGRE/cmake/modules"
    "${CMAKE_CURRENT_SOURCE_DIR}/OgreSDK/CMake"
)
if(NOT OGRE_CMAKE_MODULE_PATH)
    # Try additional conventional locations using OGRE_ROOT if set by user or
    # auto-detection
    if(DEFINED OGRE_ROOT)
        find_path(OGRE_CMAKE_MODULE_PATH FindOGRE.cmake HINTS "${OGRE_ROOT}/CMake" "${OGRE_ROOT}/cmake")
    endif()
endif()
if(NOT OGRE_CMAKE_MODULE_PATH)
    message(WARNING "FindOGRE.cmake not found in expected locations; will try pkg-config or config-mode find_package(OGRE)")
else()
    list(APPEND CMAKE_MODULE_PATH "${OGRE_CMAKE_MODULE_PATH}" "${CMAKE_SOURCE_DIR}/CMake")
endif()


# Find Boost module.
if (WIN32)
    set(Boost_USE_STATIC_LIBS TRUE)
else()
    # Statically linking boost to a dynamic Ogre build doesn't work on Linux
    # 64bit.
    set(Boost_USE_STATIC_LIBS ${OGRE_STATIC})
endif ()
# Android: Ogre is built static by android/build-deps.sh, with its CMake package, which gives the includes and all the
# libraries (the components and the plugins that are linked in). This is before the block that follows, which has no
# end of its own where it seems to.
if(ANDROID)
    # The targets of the Ogre package link to these.
    # The libraries are built into one prefix, outside of the toolchain's sysroot, so its headers are listed.
    list(GET CMAKE_PREFIX_PATH 0 VGEARS_ANDROID_PREFIX)
    include_directories(SYSTEM ${VGEARS_ANDROID_PREFIX}/include ${VGEARS_ANDROID_PREFIX}/include/freetype2)
    link_directories(${VGEARS_ANDROID_PREFIX}/lib ${VGEARS_ANDROID_PREFIX}/lib/OGRE)
    # Ogre's plugins are static libraries linked in: the engine installs them itself.
    include_directories(
        SYSTEM ${VGEARS_ANDROID_PREFIX}/include/OGRE/RenderSystems/GLES2
        ${VGEARS_ANDROID_PREFIX}/include/OGRE/Plugins/STBICodec
    )
    find_package(ZLIB REQUIRED)
    find_package(Freetype REQUIRED)
    find_package(OGRE CONFIG REQUIRED COMPONENTS Bites Overlay RTShaderSystem)
    message(STATUS "Using OGRE for Android: includes=${OGRE_INCLUDE_DIRS} libraries=${OGRE_LIBRARIES}")
endif()
if (MINGW)
    # The Boost find module looks for libraries named libboost_*, but CMake already prefixes the names it searches
    # with "lib". This is the workaround.
    set(CMAKE_FIND_LIBRARY_PREFIXES ${CMAKE_FIND_LIBRARY_PREFIXES} "")
endif ()
# Components that need linking (NB does not include header-only components like
# bind).
set(OGRE_BOOST_COMPONENTS thread date_time)
find_package(Boost COMPONENTS ${OGRE_BOOST_COMPONENTS} QUIET)
if (NOT Boost_FOUND)
    set(Boost_USE_STATIC_LIBS NOT ${Boost_USE_STATIC_LIBS})
    find_package(Boost COMPONENTS ${OGRE_BOOST_COMPONENTS} QUIET)
endif()
if(Boost_FOUND AND Boost_VERSION GREATER 104900)
    set(OGRE_BOOST_COMPONENTS thread date_time system chrono)
    find_package(Boost COMPONENTS ${OGRE_BOOST_COMPONENTS} QUIET)
endif()

# Set up referencing of Boost.
if (NOT APPLE)
    add_definitions(-DBOOST_ALL_NO_LIB)
endif()
if (Boost_LIBRARIES STREQUAL "")
    message(STATUS "Boost_LIBRARIES is not set yet; will attempt robust fallbacks later")
endif()

#message(STATUS "DEBUG: entering Boost detection; BOOST_COMPONENTS=${BOOST_COMPONENTS} BOOST_LINK_LIBS=${BOOST_LINK_LIBS}")


# Find packages required for V-Gears.
# Prefer pkg-config discovery for OGRE (works with system packages). If
# pkg-config finds OGRE, populate OGRE_INCLUDE_DIRS and OGRE_LIBRARIES and
# skip find_package(OGRE). Otherwise fall back to the existing FindOGRE logic.
find_package(PkgConfig QUIET)
if(NOT DEFINED OGRE_PKG_FOUND)
    if(PKG_CONFIG_FOUND)
        # pkg-config already attempted above; if OGRE_PKG_FOUND is set, use it.
        if(DEFINED _ogre_pkgs_FOUND AND _ogre_pkgs_FOUND)
            set(OGRE_PKG_FOUND TRUE)
            # OGRE_INCLUDE_DIRS/OGRE_LIBRARIES were set earlier when
            # _ogre_pkgs was found.
        endif()
    endif()
endif()
if(NOT OGRE_PKG_FOUND)
    find_package(OGRE REQUIRED QUIET)
else()
    message(STATUS "Using OGRE from pkg-config: includes=${OGRE_INCLUDE_DIRS}")
endif()

# If pkg-config was used, try to locate common OGRE component libraries
if(OGRE_PKG_FOUND)
    set(_extra_ogre_libs)
    foreach(_comp IN ITEMS OgreOverlay OgreBites OgreRTShaderSystem)
        find_library(_lib_${_comp} ${_comp} HINTS ${OGRE_ROOT} /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib PATHS ${OGRE_ROOT}/lib)
        if(_lib_${_comp})
            list(APPEND _extra_ogre_libs ${_lib_${_comp}})
            message(STATUS "Found OGRE component ${_comp}: ${_lib_${_comp}}")
        endif()
    endforeach()
    if(_extra_ogre_libs)
        list(APPEND OGRE_LIBRARIES ${_extra_ogre_libs})
    endif()
    list(REMOVE_DUPLICATES OGRE_LIBRARIES)
    # Display final OGRE libraries that will be linked
    message(STATUS "Using OGRE_LIBRARIES: ${OGRE_LIBRARIES}")
endif()

# Find OIS. Android has its own (see android/ois), with nothing to find or link.
if(ANDROID)
    unset(OIS_INCLUDE_DIRS CACHE)
    unset(OIS_INCLUDE_DIR CACHE)
else()
    find_package(OIS QUIET)
endif()
if(NOT OIS_FOUND AND NOT ANDROID)
    find_library(_ois_lib NAMES OIS libOIS ois HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_ois_lib)
        set(OIS_LIBRARIES ${_ois_lib})
        message(STATUS "Found OIS library: ${_ois_lib}")
    else()
        message(STATUS "OIS not found by find_package; will attempt to continue and emit clearer diagnostics later.")
    endif()
endif()

# Find OpenAL.
find_package(OpenAL QUIET)
if(NOT OPENAL_FOUND AND PKG_CONFIG_FOUND)
    pkg_check_modules(_openal_pkgs QUIET openal)
    if(_openal_pkgs_FOUND)
        list(APPEND OPENAL_LIBRARY ${_openal_pkgs_LIBRARIES})
        list(APPEND OPENAL_INCLUDE_DIR ${_openal_pkgs_INCLUDE_DIRS})
        message(STATUS "Found OpenAL via pkg-config: ${_openal_pkgs_LIBRARIES}")
    endif()
endif()
if(NOT OPENAL_FOUND AND NOT OPENAL_LIBRARY)
    find_library(_openal_lib NAMES openal libopenal OpenAL openal32 HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_openal_lib)
        set(OPENAL_LIBRARY ${_openal_lib})
        message(STATUS "Found OpenAL library: ${_openal_lib}")
    endif()
endif()

# Find OggVorbis.
find_package(OggVorbis QUIET)
if(NOT OGGVORBIS_FOUND)
    find_library(_vorbisfile_lib NAMES vorbisfile libvorbisfile HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    find_library(_vorbis_lib NAMES vorbis libvorbis HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    find_library(_ogg_lib NAMES ogg libogg HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    set(_ovlibs)
    if(_vorbisfile_lib)
        list(APPEND _ovlibs ${_vorbisfile_lib})
    endif()
    if(_vorbis_lib)
        list(APPEND _ovlibs ${_vorbis_lib})
    endif()
    if(_ogg_lib)
        list(APPEND _ovlibs ${_ogg_lib})
    endif()
    if(_ovlibs)
        set(OGGVORBIS_LIBRARIES ${_ovlibs})
        message(STATUS "Found Ogg/Vorbis libraries: ${_ovlibs}")
    else()
        message(STATUS "Ogg/Vorbis not found by find_package; will attempt to continue and emit clearer diagnostics later.")
    endif()
endif()

# The libraries of Android are static, and the order of a static link matters: the one that uses the others goes first.
if(ANDROID)
    set(OGGVORBIS_LIBRARIES
        ${VGEARS_ANDROID_PREFIX}/lib/libvorbisfile.a ${VGEARS_ANDROID_PREFIX}/lib/libvorbis.a ${VGEARS_ANDROID_PREFIX}/lib/libogg.a)
endif()

# If the installer is requested, ensure Qt is available. If Qt is missing,
# disable the installer to avoid compilation failures.
if(BUILD_INSTALLER)
    # Optional user-provided hint: allow passing a single path that contains
    # the Qt CMake config directories (e.g. '/usr/lib/x86_64-linux-gnu/cmake').
    set(QT_DIR_HINT "" CACHE PATH "Optional hint for Qt CMake config directory (parent of Qt5/Qt6)")
    if(QT_DIR_HINT)
        # If user passed a hint, set Qt5_DIR/Qt6_DIR to assist find_package.
        if(EXISTS "${QT_DIR_HINT}/Qt5")
            set(Qt5_DIR "${QT_DIR_HINT}/Qt5" CACHE PATH "Qt5 dir from hint" FORCE)
        elseif(EXISTS "${QT_DIR_HINT}/Qt5Core")
            set(Qt5_DIR "${QT_DIR_HINT}/Qt5Core" CACHE PATH "Qt5 dir from hint" FORCE)
        endif()
        if(EXISTS "${QT_DIR_HINT}/Qt6")
            set(Qt6_DIR "${QT_DIR_HINT}/Qt6" CACHE PATH "Qt6 dir from hint" FORCE)
        endif()
    endif()
    # Try Qt5 first, then fall back to Qt6. Prefer imported targets for linking.
    find_package(Qt5 COMPONENTS Core Widgets Gui QUIET)
    # Debugging: print detected Qt5 variables/targets when present
    if(TARGET Qt5::Core)
        message(STATUS "Qt5 imported: target Qt5::Core is available")
    endif()
    message(STATUS "Qt5Core_FOUND=${Qt5Core_FOUND} Qt5Widgets_FOUND=${Qt5Widgets_FOUND} Qt5Gui_FOUND=${Qt5Gui_FOUND}")
    # Some distro setups place Qt config files in nonstandard cmake dirs that
    # CMake may not probe. If the normal find_package didn't create imported
    # targets or set FOUND variables, probe common Qt config locations and
    # retry find_package with explicit hints.
    if(NOT (TARGET Qt5::Core OR Qt5Core_FOUND))
        set(_qt_candidate_dirs
            /usr/lib/x86_64-linux-gnu/cmake/Qt5
            /usr/lib/x86_64-linux-gnu/cmake/Qt5Core
            /usr/lib/cmake/Qt5
            /usr/lib64/cmake/Qt5
            /usr/local/lib/cmake/Qt5
            $ENV{HOME}/.local/lib/cmake/Qt5
        )
        foreach(_qd IN LISTS _qt_candidate_dirs)
            if(EXISTS "${_qd}/Qt5Config.cmake" OR EXISTS "${_qd}/Qt5CoreConfig.cmake")
                message(STATUS "Found Qt5 config file under ${_qd}; retrying find_package(Qt5) with PATHS hint")
                set(Qt5_DIR "${_qd}" CACHE PATH "Detected Qt5 dir" FORCE)
                find_package(Qt5 COMPONENTS Core Widgets Gui QUIET PATHS "${_qd}")
                break()
            endif()
        endforeach()
    endif()

    if(TARGET Qt5::Core OR Qt5Core_FOUND)
        set(QT_LINK_LIBS Qt5::Core Qt5::Widgets Qt5::Gui)
        if(DEFINED Qt5Core_INCLUDE_DIRS)
            set(QT_INCLUDE_DIRS ${Qt5Core_INCLUDE_DIRS})
        endif()
        message(STATUS "Found Qt5; installer will be built using Qt5.")
    else()
        find_package(Qt6 COMPONENTS Core Widgets Gui QUIET)
        if(NOT (TARGET Qt6::Core OR Qt6Core_FOUND))
            # Retry probing common Qt6 cmake locations as well
            set(_qt6_candidate_dirs
                /usr/lib/x86_64-linux-gnu/cmake/Qt6
                /usr/lib/cmake/Qt6
                /usr/lib64/cmake/Qt6
                /usr/local/lib/cmake/Qt6
                $ENV{HOME}/.local/lib/cmake/Qt6
            )
            foreach(_qd IN LISTS _qt6_candidate_dirs)
                if(EXISTS "${_qd}/Qt6Config.cmake" OR EXISTS "${_qd}/Qt6CoreConfig.cmake")
                    message(STATUS "Found Qt6 config file under ${_qd}; retrying find_package(Qt6) with PATHS hint")
                    set(Qt6_DIR "${_qd}" CACHE PATH "Detected Qt6 dir" FORCE)
                    find_package(Qt6 COMPONENTS Core Widgets Gui QUIET PATHS "${_qd}")
                    break()
                endif()
            endforeach()
        endif()
        if(TARGET Qt6::Core OR Qt6Core_FOUND)
            set(QT_LINK_LIBS Qt6::Core Qt6::Widgets Qt6::Gui)
            set(QT_INCLUDE_DIRS)
            message(STATUS "Found Qt6; installer will be built using Qt6.")
        else()
            # Attempt a pragmatic fallback: search for Qt headers/libs in common
            # distro include/lib locations and link manually if found. This is
            # less featureful than using the Qt CMake config (imported targets),
            # but it helps the installer build on systems where Qt dev packages
            # are installed but config-mode find_package didn't succeed.
            set(_qt_fallback_includes)
            set(_qt_fallback_libs)
            set(_qt_inc_candidates /usr/include/qt5 /usr/include/x86_64-linux-gnu/qt5 /usr/include)
            foreach(_inc IN LISTS _qt_inc_candidates)
                if(EXISTS "${_inc}/QtCore/QtGlobal")
                    list(APPEND _qt_fallback_includes ${_inc})
                    message(STATUS "Pragmatic Qt fallback: found headers under ${_inc}")
                    break()
                endif()
            endforeach()
            # Try to find Qt5 libraries by SONAME/name
            foreach(_libname IN ITEMS Qt5Core Qt5Widgets Qt5Gui)
                find_library(_qtl NAMES ${_libname} ${_libname}.so lib${_libname}.so HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
                if(_qtl)
                    list(APPEND _qt_fallback_libs ${_qtl})
                    message(STATUS "Pragmatic Qt fallback: found ${_libname}: ${_qtl}")
                endif()
            endforeach()
            if(_qt_fallback_libs AND _qt_fallback_includes)
                set(QT_LINK_LIBS ${_qt_fallback_libs})
                set(QT_INCLUDE_DIRS ${_qt_fallback_includes})
                message(STATUS "Using pragmatic Qt fallback (manual include/libs). Installer will be built.")
            else()
                # As a last resort, and only when deterministic fallbacks are
                # enabled, inject generic Qt5 linker flags and common include
                # paths so the installer can still be built on Debian/Ubuntu-like
                # systems where the config-mode package lookup didn't succeed.
                if(USE_DETERMINISTIC_FALLBACKS)
                    message(STATUS "Pragmatic Qt fallback failed; using generic Qt -l flags and include paths as last resort")
                    set(QT_LINK_LIBS -lQt5Core -lQt5Widgets -lQt5Gui)
                    set(QT_INCLUDE_DIRS /usr/include/qt5 /usr/include/x86_64-linux-gnu/qt5)
                else()
                    message(WARNING "BUILD_INSTALLER requested but Qt5/Qt6 not found and pragmatic fallback failed. Disabling installer build. Install Qt dev packages or set BUILD_INSTALLER=OFF.")
                    set(BUILD_INSTALLER OFF CACHE BOOL "Build the V-Gears-Installer" FORCE)
                endif()
            endif()
        endif()
    endif()
endif()

# Find TinyXML
find_package(TinyXML QUIET)
if(NOT TinyXML_FOUND)
    find_library(_tinyxml_lib NAMES tinyxml libtinyxml TiXml TiXmlDocument HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
    if(_tinyxml_lib)
        set(TinyXML_LIBRARIES ${_tinyxml_lib})
        message(STATUS "Found TinyXML library: ${_tinyxml_lib}")
    else()
        message(STATUS "TinyXML not found by find_package; will attempt to continue and emit clearer diagnostics later.")
    endif()
endif()

# Find Boost module with common components and fall back to robust per-component search
set(BOOST_COMPONENTS program_options filesystem thread system chrono)
# First try to pick up modern imported targets (Boost::component)
set(BOOST_LINK_LIBS)
foreach(_comp IN LISTS BOOST_COMPONENTS)
    if(TARGET Boost::${_comp})
        list(APPEND BOOST_LINK_LIBS Boost::${_comp})
    endif()
endforeach()

# Next try the classic find_package that populates Boost_LIBRARIES
if(NOT BOOST_LINK_LIBS)
    find_package(Boost COMPONENTS ${BOOST_COMPONENTS} QUIET)
    if(NOT Boost_FOUND)
        # Try toggling static preference once
        set(Boost_USE_STATIC_LIBS NOT ${Boost_USE_STATIC_LIBS})
        find_package(Boost COMPONENTS ${BOOST_COMPONENTS} QUIET)
    endif()
    if(Boost_FOUND AND Boost_LIBRARIES)
        list(APPEND BOOST_LINK_LIBS ${Boost_LIBRARIES})
        message(STATUS "Found Boost (find_package): ${Boost_VERSION}; libraries: ${Boost_LIBRARIES}")
    endif()
endif()

# Final fallback: search for per-component shared objects in common lib dirs
if(NOT BOOST_LINK_LIBS)
    foreach(_comp IN LISTS BOOST_COMPONENTS)
        # Look for any versioned libboost_${comp}*.so* file
        file(GLOB _found_libs
            /usr/lib*/libboost_${_comp}*.so*
            /usr/local/lib*/libboost_${_comp}*.so*
        )
        if(_found_libs)
            # Prefer the first (usually the SONAME symlink), but append all found to be safe
            list(APPEND BOOST_LINK_LIBS ${_found_libs})
            message(STATUS "Found boost ${_comp}: ${_found_libs}")
        else()
            message(STATUS "Not found: boost ${_comp} not found in standard lib dirs")
        endif()
    endforeach()
    if(NOT BOOST_LINK_LIBS)
        message(STATUS "No Boost libs found; linking will fail. Install libboost-*-dev packages.")
    endif()
endif()

# Try a direct SONAME-style find_library pass for each component (preferred:
# yields absolute paths like /usr/lib/x86_64-linux-gnu/libboost_program_options.so.1.83.0).
if(NOT BOOST_LINK_LIBS)
    foreach(_comp IN LISTS BOOST_COMPONENTS)
        # try common SONAME/filename variants so find_library returns full paths
        find_library(_boost_soname
            NAMES libboost_${_comp}.so libboost_${_comp} boost_${_comp} boost_${_comp}.so
            HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib
            PATH_SUFFIXES . lib lib64
        )
        if(_boost_soname)
            list(APPEND BOOST_LINK_LIBS ${_boost_soname})
            message(STATUS "Found Boost SONAME for ${_comp}: ${_boost_soname}")
        endif()
    endforeach()
    if(NOT BOOST_LINK_LIBS)
        message(STATUS "SONAME pass did not find Boost libs; falling back to -l flags next.")
    endif()
endif()

# If previous attempts didn't produce usable lib paths, fall back to linker flags
# using common Boost library names so the system linker searches standard paths.
if(NOT BOOST_LINK_LIBS)
    if(USE_DETERMINISTIC_FALLBACKS)
        find_library(_boost_system_lib
            NAMES boost_system libboost_system
            HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib
            PATH_SUFFIXES . lib lib64
        )
        set(_generic_boost_flags -lboost_program_options -lboost_filesystem -lboost_thread -lboost_chrono)
        if(_boost_system_lib)
            list(APPEND _generic_boost_flags ${_boost_system_lib})
        else()
            message(STATUS "Boost.System library not found; omitting boost_system from generic Boost flags.")
        endif()
        set(BOOST_LINK_LIBS ${_generic_boost_flags})
        message(STATUS "Using generic Boost flags: ${BOOST_LINK_LIBS}")
    else()
        message(WARNING "Boost libraries not found and USE_DETERMINISTIC_FALLBACKS is OFF. Install libboost-*-dev packages or provide Boost hints (Boost_DIR/Boost_INCLUDE_DIR).")
    endif()
endif()

# Deduplicate and export a stable list for later linking
list(REMOVE_DUPLICATES BOOST_LINK_LIBS)
message(STATUS "Final BOOST_LINK_LIBS: ${BOOST_LINK_LIBS}")

# Root source dir for V-Gears sources (used for include paths).
if(NOT DEFINED VGEARS_SOURCE_DIR)
    set(VGEARS_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR})
endif()

# Ensure OgreBites (WindowEventUtilities) is explicitly found and linked when
# available.
if(NOT OGRE_LIBRARIES)
    set(OGRE_LIBRARIES)
endif()
find_library(_ogrebites_lib NAMES OgreBites libOgreBites OgreBites.so HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib ${OGRE_ROOT}/lib)
if(_ogrebites_lib)
    list(FIND OGRE_LIBRARIES ${_ogrebites_lib} _idx)
    if(_idx EQUAL -1)
        list(APPEND OGRE_LIBRARIES ${_ogrebites_lib})
        message(STATUS "Explicitly found OgreBites: ${_ogrebites_lib}")
    endif()
else()
    message(STATUS "OgreBites not found by explicit search; OgreBites symbols may be unresolved.")
endif()

# As a last-resort deterministic fallback, append the system path if the file
# exists.
if(NOT OGRE_LIBRARIES MATCHES ".*OgreBites.*")
    if(USE_DETERMINISTIC_FALLBACKS)
        if(EXISTS "/usr/lib/x86_64-linux-gnu/libOgreBites.so")
            list(APPEND OGRE_LIBRARIES "/usr/lib/x86_64-linux-gnu/libOgreBites.so")
            message(STATUS "Appended deterministic OgreBites path: /usr/lib/x86_64-linux-gnu/libOgreBites.so")
        endif()
    else()
        message(WARNING "OgreBites not found and USE_DETERMINISTIC_FALLBACKS is OFF. Set OGRE_ROOT or install OGRE dev packages.")
    endif()
endif()


# Compiler options.
if(APPLE) # Apple specific options
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -m32")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -m32")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -m32")
endif()
if(WIN32) # Check usage and remove if uneccessary
    add_definitions(-DWIN32 -D__WIN32__ -D_WINDOWS)
    # V-Gears is linked statically: do not mark its classes dllimport.
    add_definitions(-DVGEARS_STATIC_LIB)
    # Compiler and linker options. Not for the resource compiler (windres), which rejects them.
    add_compile_options(
    "$<$<NOT:$<COMPILE_LANGUAGE:RC>>:-W;-mthreads;-fmessage-length=0;-fexceptions;-fident>"
    "$<$<NOT:$<COMPILE_LANGUAGE:RC>>:-Wl,--enable-runtime-pseudo-reloc;-Wl,--enable-auto-image-base;-Wl,--add-stdcall-alias>"
    )
endif()
if (MSVC)
    # Build cpp files on all cores, up virtual mem for PCH's as cotire really
    # makes the compiler scream.
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP /Zm193")
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
endif()
# Coverage and sanitizers: see CMake/Instrumentation.cmake (ENABLE_COVERAGE, ENABLE_SANITIZERS).
# Prefer target-level compile definitions and options below (kept conservative).


# Source files. Each folder lists its own in its CMakeLists.txt, with this function. They are collected in a global
# property, as paths relative to this directory.
function(vgears_sources)
    foreach(_source IN LISTS ARGN)
        file(RELATIVE_PATH _path "${PROJECT_SOURCE_DIR}/src" "${CMAKE_CURRENT_SOURCE_DIR}/${_source}")
        set_property(GLOBAL APPEND PROPERTY VGEARS_SOURCES "${_path}")
    endforeach()
endfunction()

add_subdirectory(app)
add_subdirectory(common)
add_subdirectory(engine)
add_subdirectory(formats)
add_subdirectory(modules)
# The folders of the installer. Its target is defined later, in installer/CMakeLists.txt.
add_subdirectory(installer/cli)
add_subdirectory(installer/decompiler)
add_subdirectory(installer/effects)
add_subdirectory(installer/extractors)
add_subdirectory(installer/formats)
add_subdirectory(installer/gui)
add_subdirectory(installer/steps)
add_subdirectory(installer/support)
vgears_sources(installer/main.cpp)

# libvgears has every source, and the game all of them but the ones of the installer. The list is sorted, so the link
# order doesn't depend on the order of the folders.
get_property(VGEARS_SOURCE_FILES GLOBAL PROPERTY VGEARS_SOURCES)
list(SORT VGEARS_SOURCE_FILES)

# If installer is disabled, remove installer sources from the collected list
if(NOT BUILD_INSTALLER)
    set(_removed_count 0)
    foreach(_f IN LISTS VGEARS_SOURCE_FILES)
        if(_f MATCHES "installer/")
            list(REMOVE_ITEM VGEARS_SOURCE_FILES ${_f})
            math(EXPR _removed_count "${_removed_count} + 1")
        endif()
    endforeach()
    if(_removed_count GREATER 0)
        message(STATUS "Removed ${_removed_count} installer source(s) because BUILD_INSTALLER=OFF")
    endif()
endif()

# Conservative global Qt include probe (ensure headers visible when
# generating libvgears target). Prefer distro qt5 include locations.
set(_qt_global_candidates /usr/include/x86_64-linux-gnu/qt5 /usr/include/qt5 /usr/include)
# The host's headers are not for a cross-build (Android has no Qt in the engine).
if(ANDROID)
    set(_qt_global_candidates)
endif()
foreach(_qinc IN LISTS _qt_global_candidates)
    if(EXISTS "${_qinc}/QtCore/QtGlobal")
        message(STATUS "Global probe: adding Qt include directory ${_qinc}")
        include_directories(BEFORE PRIVATE ${_qinc})
        break()
    endif()
endforeach()
# Ensure UI headers generated by uic are available before compiling
# libvgears. Some build order setups (unity/PCH/cotire) may attempt to
# compile sources that include generated `ui_*.h` before uic runs, so add
# an explicit custom command/target to generate the header.
set(_ui_src "${CMAKE_CURRENT_SOURCE_DIR}/installer/gui/MainWindow.ui")
# Place generated headers under the build tree parallel to the source dir
# CMAKE_CURRENT_BINARY_DIR is <build>/src so append 'installer' (not
# 'src/installer').
set(_ui_out "${CMAKE_CURRENT_BINARY_DIR}/installer_ui/ui_MainWindow.h")
find_program(QT_UIC_EXECUTABLE NAMES uic uic-qt5 PATHS /usr/lib/qt5/bin /usr/bin /usr/local/bin)
if(QT_UIC_EXECUTABLE AND EXISTS "${_ui_src}")
    add_custom_command(
        OUTPUT "${_ui_out}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/installer_ui"
        COMMAND ${QT_UIC_EXECUTABLE} -o "${_ui_out}" "${_ui_src}"
        DEPENDS "${_ui_src}"
        COMMENT "Generating ui_MainWindow.h via uic"
        VERBATIM
    )
    add_custom_target(generate_ui_files DEPENDS "${_ui_out}")
    set(_GENERATED_UI_TARGET generate_ui_files)
endif()

# Directory with the system's Ogre plugins (RenderSystem_GL, Codec_STBI...). V-Gears looks for the plugins listed in
# plugins.cfg there after the data directory and the directory of the executable (see common/OgrePlugins.h).
# Packagers can set it, for example -DVGEARS_OGRE_PLUGIN_DIR=/usr/lib/x86_64-linux-gnu/OGRE.
set(_vgears_default_plugin_dir "")
if(OGRE_PLUGIN_DIR)
    set(_vgears_default_plugin_dir "${OGRE_PLUGIN_DIR}")
elseif(PKG_CONFIG_FOUND)
    pkg_get_variable(_vgears_default_plugin_dir OGRE plugindir)
endif()
set(VGEARS_OGRE_PLUGIN_DIR "${_vgears_default_plugin_dir}" CACHE PATH "Directory of the Ogre plugins")
message(STATUS "Ogre plugin directory: ${VGEARS_OGRE_PLUGIN_DIR}")

# OIS has no backend for Android: its headers and an Android keyboard, mouse and manager are compiled in (see android/ois).
if(ANDROID)
    list(APPEND VGEARS_SOURCE_FILES ${CMAKE_SOURCE_DIR}/android/ois/OISAndroid.cpp)
    include_directories(BEFORE ${CMAKE_SOURCE_DIR}/android/ois)
endif()

add_library(libvgears STATIC ${VGEARS_SOURCE_FILES})
if(BUILD_INSTALLER)
    target_include_directories(libvgears PRIVATE ${VGEARS_X86EMU_INCLUDE_DIR})
endif()
target_sources(libvgears PRIVATE installer/extractors/SfxDump.c)
# Ensure generated ui headers are created before compiling libvgears
if(DEFINED _GENERATED_UI_TARGET)
    add_dependencies(libvgears ${_GENERATED_UI_TARGET})
    # Generated ui headers live in <build>/src/installer
    target_include_directories(libvgears PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/installer_ui")
endif()

# Ensure platform macro for scummsys.h selection on Unix
if(UNIX)
    target_compile_definitions(libvgears PRIVATE POSIX)
endif()
if(USE_COTIRE)
    cotire(libvgears)
endif()
SET_PROPERTY(TARGET libvgears PROPERTY FOLDER "build/libvgears")

# Attach include directories and compile definitions to `libvgears` target.
target_include_directories(libvgears
    PUBLIC
        ${VGEARS_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/installer
        ${CMAKE_CURRENT_BINARY_DIR}/installer
        ${Boost_INCLUDE_DIR}
        ${OIS_INCLUDE_DIRS}
        ${OGRE_INCLUDE_DIRS}
        ${OGRE_INCLUDE_DIRS}/Overlay
        ${OGRE_INCLUDE_DIRS}/Bites
        ${VGEARS_LUAJIT_INCLUDE_DIRS}
        ${QT_INCLUDE_DIRS}
)
if(DEFINED _GENERATED_UI_TARGET)
    target_include_directories(libvgears BEFORE PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/installer_ui")
endif()
    target_link_libraries(libvgears PUBLIC ${VGEARS_LUAJIT_LIBRARIES})
# WindowSize.cpp resizes the X11 window directly.
if(UNIX AND NOT APPLE)
    find_library(VGEARS_X11_LIBRARY NAMES X11)
    if(VGEARS_X11_LIBRARY)
        target_link_libraries(libvgears PUBLIC ${VGEARS_X11_LIBRARY})
    endif()
endif()

# The icon of the game window under X11 (engine/graphics/WindowIcon.cpp): the PNG files of logo/icons, put in the
# executable as arrays. Under Windows the icon is a resource of the executable (app/v-gears.rc).
if(VGEARS_X11_LIBRARY)
    set(_icon_source "${CMAKE_BINARY_DIR}/generated/WindowIconData.cpp")
    set(_icon_code "// Generated by src/CMakeLists.txt from logo/icons.\n#include <cstddef>\n")
    set(_icon_list "")
    set(_icon_index 0)
    foreach(_size 16 24 32 48 64 128)
        set(_png "${PROJECT_SOURCE_DIR}/logo/icons/${_size}x${_size}/v-gears.png")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_png}")
        file(READ "${_png}" _hex HEX)
        string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _hex "${_hex}")
        string(APPEND _icon_code "static const unsigned char ICON_${_icon_index}[] = {${_hex}};\n")
        string(APPEND _icon_list "{ICON_${_icon_index}, sizeof(ICON_${_icon_index})},")
        math(EXPR _icon_index "${_icon_index} + 1")
    endforeach()
    string(APPEND _icon_code
        "struct WindowIconFile{const unsigned char* data; std::size_t size;};\n"
        "extern const WindowIconFile WINDOW_ICON_FILES[] = {${_icon_list}};\n"
        "extern const std::size_t WINDOW_ICON_FILE_COUNT = ${_icon_index};\n"
    )
    # Copied only when it changes, so the game isn't built again at each configuration.
    file(WRITE "${_icon_source}.tmp" "${_icon_code}")
    configure_file("${_icon_source}.tmp" "${_icon_source}" COPYONLY)
    set(VGEARS_WINDOW_ICON_SOURCE "${_icon_source}")
    target_sources(libvgears PRIVATE "${VGEARS_WINDOW_ICON_SOURCE}")
    set_source_files_properties(engine/graphics/WindowIcon.cpp PROPERTIES COMPILE_DEFINITIONS VGEARS_WINDOW_ICON_DATA)
endif()
target_compile_definitions(libvgears PUBLIC TIXML_USE_STL)
target_compile_definitions(libvgears PUBLIC VGEARS_OGRE_PLUGIN_DIR="${VGEARS_OGRE_PLUGIN_DIR}")
if(NOT MSVC)
    target_compile_options(libvgears PRIVATE -fPIC)
endif()

# If Qt link libraries were detected (imported targets or fallback libs), link
# them to libvgears so imported-target include directories are propagated to
# installer/source compilation. This ensures Qt headers are available when
# compiling installer sources into the static lib.
if(QT_LINK_LIBS)
    message(STATUS "Linking libvgears with Qt libraries: ${QT_LINK_LIBS}")
    target_link_libraries(libvgears PUBLIC ${QT_LINK_LIBS})
endif()

# If QT_LINK_LIBS were provided but QT_INCLUDE_DIRS ended up empty (for example
# when generic -l flags were injected), try a conservative probe for common Qt
# include locations and attach them to the target so compiler `-I` flags are
# present when building installer sources.
if(QT_LINK_LIBS AND (NOT QT_INCLUDE_DIRS))
    set(_qt_probe_candidates /usr/include/qt5 /usr/include/x86_64-linux-gnu/qt5 /usr/include)
    foreach(_qi IN LISTS _qt_probe_candidates)
        if(EXISTS "${_qi}/QtCore/QtGlobal")
            message(STATUS "Detected Qt headers under ${_qi}; setting QT_INCLUDE_DIRS")
            set(QT_INCLUDE_DIRS ${_qi} CACHE PATH "Detected Qt include dir" FORCE)
            break()
        endif()
    endforeach()
endif()

if(QT_INCLUDE_DIRS)
    message(STATUS "Adding Qt include dirs to libvgears: ${QT_INCLUDE_DIRS}")
    target_include_directories(libvgears PUBLIC ${QT_INCLUDE_DIRS})
endif()


# Generate v-gears executable
# Ensure installer sources are not compiled into the main executable; the
# installer is built separately under `src/installer`. Remove any installer
# sources from the source list used for the `v-gears` executable.
foreach(_f IN LISTS VGEARS_SOURCE_FILES)
    if(_f MATCHES "^installer/")
        list(REMOVE_ITEM VGEARS_SOURCE_FILES ${_f})
    endif()
endforeach()

if(ANDROID)
    # The activity loads the engine as a library (the NativeActivity of the manifest names it) and calls android_main,
    # which is in the glue of the NDK together with the thread that reads the messages of the system.
    set(_glue ${ANDROID_NDK}/sources/android/native_app_glue)
    add_library(v-gears SHARED ${VGEARS_SOURCE_FILES} ${_glue}/android_native_app_glue.c)
    target_include_directories(v-gears PRIVATE ${_glue})
    # Ogre's Android window, which the activity tells when its surface is lost or created again.
    foreach(_d IN ITEMS "" /EGL /EGL/Android)
        target_include_directories(v-gears PRIVATE ${VGEARS_ANDROID_PREFIX}/include/OGRE/RenderSystems/GLSupport${_d})
    endforeach()
    # android_main is only referenced by the glue.
    set_target_properties(v-gears PROPERTIES LINK_FLAGS "-Wl,-u,ANativeActivity_onCreate")
else()
    add_executable(v-gears ${VGEARS_SOURCE_FILES})
    if(WIN32)
        # The icon of the executable and of its window.
        configure_file(app/v-gears.rc.in "${CMAKE_BINARY_DIR}/generated/v-gears.rc" @ONLY)
        target_sources(v-gears PRIVATE "${CMAKE_BINARY_DIR}/generated/v-gears.rc")
    endif()
endif()
if(VGEARS_WINDOW_ICON_SOURCE)
    target_sources(v-gears PRIVATE "${VGEARS_WINDOW_ICON_SOURCE}")
endif()
SET_PROPERTY(TARGET v-gears PROPERTY FOLDER "build/v-gears")
if(APPLE)
    target_link_libraries(v-gears "-framework CoreFoundation -framework Cocoa -framework IOKit" ${ois_lib})
endif()

if(WIN32 AND NOT (CMAKE_BUILD_TYPE MATCHES "Debug"))
    set_target_properties( v-gears PROPERTIES WIN32_EXECUTABLE ON )
    if (MSVC)
        set_target_properties(v-gears PROPERTIES LINK_FLAGS "/SUBSYSTEM:CONSOLE")
    endif()
endif()
set(VGEARS_LIBRARIES
    ${VGEARS_LUAJIT_LIBRARIES}
    ${OPENAL_LIBRARY}
    ${OGGVORBIS_LIBRARIES}
    ${OGRE_LIBRARIES}
)

# Boost 1.70 and newer ship CMake config files that create the Boost::<component> targets. Use them if the search
# above found nothing. Note that, outside MinGW, that search doesn't run: the if(MINGW) block near the top of this file
# is never closed where it should be, and it covers all the library detection down to the source list.
# Boost.System and Boost.Chrono are optional: System is header-only in recent versions.
if(NOT BOOST_LINK_LIBS)
    find_package(Boost CONFIG QUIET COMPONENTS program_options filesystem thread OPTIONAL_COMPONENTS system chrono)
    foreach(_comp IN ITEMS program_options filesystem thread system chrono)
        if(TARGET Boost::${_comp})
            list(APPEND BOOST_LINK_LIBS Boost::${_comp})
        endif()
    endforeach()
    if(BOOST_LINK_LIBS)
        message(STATUS "Found Boost ${Boost_VERSION} (CMake config): ${BOOST_LINK_LIBS}")
    endif()
endif()

# Ensure we have something for Boost; if BOOST_LINK_LIBS is empty, inject
# generic `-lboost_*` flags directly so the system linker will attempt to
# resolve them from standard library search paths.
if(NOT BOOST_LINK_LIBS)
    if(USE_DETERMINISTIC_FALLBACKS)
        find_library(_boost_system_lib
            NAMES boost_system libboost_system
            HINTS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib
            PATH_SUFFIXES . lib lib64
        )
        set(_generic_boost_flags -lboost_program_options -lboost_filesystem -lboost_thread -lboost_chrono)
        if(_boost_system_lib)
            list(APPEND _generic_boost_flags -lboost_system)
        endif()
        set(BOOST_LINK_LIBS ${_generic_boost_flags})
        message(STATUS "Injecting generic Boost -l flags into link list: ${_generic_boost_flags}")
    else()
        message(WARNING "Boost not found and deterministic fallbacks disabled; build may fail. Install libboost-*-dev or provide Boost hints.")
    endif()
endif()

# `BOOST_LINK_LIBS` should have been computed earlier (imported targets,
# find_package, or the robust per-component fallback). Append whatever was found
# into the final link list for the executable.
# The component search at the top may have found only some of the libraries V-Gears links (it only looks for the ones
# Ogre needs on some platforms): add the missing ones from the Boost CMake config.
find_package(Boost CONFIG QUIET COMPONENTS filesystem program_options)
foreach(_comp IN ITEMS filesystem program_options)
    if(TARGET Boost::${_comp} AND NOT "Boost::${_comp}" IN_LIST BOOST_LINK_LIBS)
        list(APPEND BOOST_LINK_LIBS Boost::${_comp})
    endif()
endforeach()
list(APPEND VGEARS_LIBRARIES ${BOOST_LINK_LIBS} ${OIS_LIBRARIES} ${TinyXML_LIBRARIES})
if(ANDROID)
    # Ogre uses the CPU features of the NDK (a source file of it), the log, and the system's EGL and GLES.
    add_library(cpufeatures STATIC ${ANDROID_NDK}/sources/android/cpufeatures/cpu-features.c)
    target_include_directories(cpufeatures PUBLIC ${ANDROID_NDK}/sources/android/cpufeatures)
    # The plugins come first: they use Ogre's main library.
    set(VGEARS_LIBRARIES RenderSystem_GLES2Static OgreGLSupportStatic Codec_STBIStatic ${VGEARS_LIBRARIES})
    list(APPEND VGEARS_LIBRARIES cpufeatures log android EGL GLESv3 z)
endif()
if(VGEARS_X11_LIBRARY)
    list(APPEND VGEARS_LIBRARIES ${VGEARS_X11_LIBRARY})
endif()
if(QT_LINK_LIBS)
    list(APPEND VGEARS_LIBRARIES ${QT_LINK_LIBS})
endif()
message(STATUS "Resolved library variables:")
message(STATUS "  OPENAL_LIBRARY=${OPENAL_LIBRARY}")
message(STATUS "  OGGVORBIS_LIBRARIES=${OGGVORBIS_LIBRARIES}")
message(STATUS "  OGRE_LIBRARIES=${OGRE_LIBRARIES}")
message(STATUS "  Boost_LIBRARIES=${Boost_LIBRARIES}")
message(STATUS "  OIS_LIBRARIES=${OIS_LIBRARIES}")
message(STATUS "  TinyXML_LIBRARIES=${TinyXML_LIBRARIES}")
if(MULTITHREADING)
    find_package (Threads REQUIRED) # Find Threads
    set(VGEARS_LIBRARIES
        ${VGEARS_LIBRARIES}
        ${CMAKE_THREAD_LIBS_INIT}
    )
endif()
message(STATUS "Final VGEARS_LIBRARIES list: ${VGEARS_LIBRARIES}")
# If OgreBites SONAME exists on the system but wasn't picked up earlier, append
# it directly to the final link list so WindowEventUtilities symbols are
#resolved at link time.
if(USE_DETERMINISTIC_FALLBACKS)
    if(EXISTS "/usr/lib/x86_64-linux-gnu/libOgreBites.so")
        list(FIND VGEARS_LIBRARIES "/usr/lib/x86_64-linux-gnu/libOgreBites.so" _found_bites)
        if(_found_bites EQUAL -1)
            list(APPEND VGEARS_LIBRARIES "/usr/lib/x86_64-linux-gnu/libOgreBites.so")
            message(STATUS "Appending system OgreBites to VGEARS_LIBRARIES: /usr/lib/x86_64-linux-gnu/libOgreBites.so")
        endif()
    endif()
else()
    # When deterministic fallbacks are disabled, warn if OgreBites is likely
    # missing.
    if(NOT OGRE_LIBRARIES MATCHES ".*OgreBites.*")
        message(WARNING "OgreBites not present in OGRE_LIBRARIES and deterministic fallbacks are disabled. Link errors may occur if OGRE dev packages are not installed.")
    endif()
endif()

target_link_libraries(v-gears ${VGEARS_LIBRARIES})

# On Windows, copy the DLLs it needs next to it (see CMake/WindowsDeploy.cmake).
include(WindowsDeploy)
vgears_deploy_windows_dlls(v-gears)

# Attach include dirs/defs/options to executable as well (uses same sources).
target_include_directories(v-gears
    PRIVATE
        ${VGEARS_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/installer
        ${CMAKE_CURRENT_BINARY_DIR}/installer
        ${Boost_INCLUDE_DIR}
        ${OIS_INCLUDE_DIRS}
        ${OGRE_INCLUDE_DIRS}
        ${OGRE_INCLUDE_DIRS}/Overlay
        ${OGRE_INCLUDE_DIRS}/Bites
        ${VGEARS_LUAJIT_INCLUDE_DIRS}
    ${QT_INCLUDE_DIRS}
)

# If UI files are generated by the uic custom target, make sure the executable
# depends on it and can see the generated headers.
if(DEFINED _GENERATED_UI_TARGET)
    add_dependencies(v-gears ${_GENERATED_UI_TARGET})
    target_include_directories(v-gears PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/installer_ui")
endif()

# Ensure platform macro for scummsys.h selection on Unix when building the main
# executable as well (same as done for libvgears).
if(UNIX)
    target_compile_definitions(v-gears PRIVATE POSIX)
endif()
target_compile_definitions(v-gears PRIVATE TIXML_USE_STL)
target_compile_definitions(v-gears PRIVATE VGEARS_OGRE_PLUGIN_DIR="${VGEARS_OGRE_PLUGIN_DIR}")
if(NOT MSVC)
    target_compile_options(v-gears PRIVATE -fPIC)
endif()


# Install v-gears (see CMake/InstallDirs.cmake).
install(TARGETS v-gears RUNTIME DESTINATION ${VGEARS_INSTALL_BINDIR} BUNDLE DESTINATION ${VGEARS_INSTALL_BINDIR})


# If installer build is enabled, ensure Qt includes/links are available for the
# `installer` subdirectory. Do this before adding the subdirectory so its
# targets inherit the settings.
if(BUILD_INSTALLER)
    # If pragmatic detection earlier set `QT_INCLUDE_DIRS`, expose them as
    # global include dirs so installer targets find headers.
    if(QT_INCLUDE_DIRS)
        include_directories(${QT_INCLUDE_DIRS})
    else()
        # Last-resort add common system Qt include paths.
        if(EXISTS "/usr/include/qt5/QtCore/QDir")
            include_directories(/usr/include/qt5 /usr/include/x86_64-linux-gnu/qt5)
            message(STATUS "Added generic Qt include paths: /usr/include/qt5")
        endif()
    endif()
    # Make sure any QT_LINK_LIBS are visible to subdirectories by appending
    # them to the global link list variable used when creating targets.
    if(QT_LINK_LIBS)
        list(APPEND VGEARS_LIBRARIES ${QT_LINK_LIBS})
    endif()

    message(STATUS "Building installer as requested (BUILD_INSTALLER=ON)")
    add_subdirectory(installer)
endif()
