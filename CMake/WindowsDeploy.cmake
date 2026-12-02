# vgears_deploy_windows_dlls(<target>)
#
# On Windows, adds a post-build step to an executable that copies the DLLs it needs next to it (the ones of MSYS2, Ogre,
# Qt...), and the Ogre plugins and the Qt platform plugin, so it runs when double-clicked, without those folders in the
# PATH. Does nothing on other platforms, and it can be turned off with -DVGEARS_DEPLOY_DLLS=OFF.
option(VGEARS_DEPLOY_DLLS "Copy the DLLs the executables need next to them (Windows only)" ON)

function(vgears_deploy_windows_dlls target)
    if(NOT WIN32 OR NOT VGEARS_DEPLOY_DLLS)
        return()
    endif()

    # Directories to look for DLLs in: the compiler's, and the ones of the libraries found.
    set(_search_dirs)
    get_filename_component(_compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    list(APPEND _search_dirs "${_compiler_dir}")
    foreach(_lib IN LISTS OGRE_LIBRARIES OPENAL_LIBRARY OGGVORBIS_LIBRARIES OIS_LIBRARIES TinyXML_LIBRARIES
            VGEARS_LUAJIT_LIBRARIES)
        if(IS_ABSOLUTE "${_lib}")
            get_filename_component(_dir "${_lib}" DIRECTORY)
            list(APPEND _search_dirs "${_dir}" "${_dir}/../bin")
        endif()
    endforeach()
    if(OGRE_ROOT)
        list(APPEND _search_dirs "${OGRE_ROOT}/bin")
    endif()
    list(APPEND _search_dirs ${CMAKE_PREFIX_PATH})
    foreach(_prefix IN LISTS CMAKE_PREFIX_PATH)
        list(APPEND _search_dirs "${_prefix}/bin")
    endforeach()
    list(REMOVE_DUPLICATES _search_dirs)

    # The Ogre plugins (RenderSystem_GL, Codec_STBI...).
    set(_extra_dlls)
    if(VGEARS_OGRE_PLUGIN_DIR AND IS_DIRECTORY "${VGEARS_OGRE_PLUGIN_DIR}")
        file(GLOB _plugins "${VGEARS_OGRE_PLUGIN_DIR}/RenderSystem_*.dll" "${VGEARS_OGRE_PLUGIN_DIR}/Codec_*.dll"
            "${VGEARS_OGRE_PLUGIN_DIR}/Plugin_*.dll")
        list(APPEND _extra_dlls ${_plugins})
    endif()

    # The Qt platform plugin, needed by the installer window.
    set(_qt_plugin)
    if(TARGET Qt5::QWindowsIntegrationPlugin)
        get_target_property(_qt_plugin Qt5::QWindowsIntegrationPlugin LOCATION)
    elseif(TARGET Qt6::QWindowsIntegrationPlugin)
        get_target_property(_qt_plugin Qt6::QWindowsIntegrationPlugin LOCATION)
    endif()
    if(NOT _qt_plugin)
        set(_qt_plugin)
    endif()

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            "-DEXE=$<TARGET_FILE:${target}>"
            "-DDEST=$<TARGET_FILE_DIR:${target}>"
            "-DSEARCH_DIRS=${_search_dirs}"
            "-DEXTRA_DLLS=${_extra_dlls}"
            "-DQT_PLUGIN=${_qt_plugin}"
            -P "${CMAKE_SOURCE_DIR}/CMake/WindowsDeployScript.cmake"
        COMMENT "Copying the DLLs of ${target}"
        VERBATIM)
endfunction()
