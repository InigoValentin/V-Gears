# Copies the DLLs an executable needs next to it, so it runs without the MSYS2 and Ogre folders in the PATH.
# Run as a post-build step (see WindowsDeploy.cmake), in script mode (cmake -P), with these variables:
#   EXE          The executable.
#   DEST         The directory to copy the DLLs to (the one of the executable).
#   SEARCH_DIRS  Directories to look for DLLs in, separated with semicolons.
#   EXTRA_DLLS   Other DLLs to copy and resolve the dependencies of, like the Ogre plugins. Optional.
#   QT_PLUGIN    The Qt platform plugin (qwindows.dll), copied to DEST/platforms. Optional.
cmake_minimum_required(VERSION 3.16)
if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif()

set(_modules "${EXE}")
foreach(_dll IN LISTS EXTRA_DLLS)
    if(EXISTS "${_dll}")
        list(APPEND _modules "${_dll}")
    endif()
endforeach()
if(QT_PLUGIN AND EXISTS "${QT_PLUGIN}")
    list(APPEND _modules "${QT_PLUGIN}")
endif()

file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES "${EXE}"
    LIBRARIES ${_modules}
    DIRECTORIES ${SEARCH_DIRS}
    RESOLVED_DEPENDENCIES_VAR _resolved
    UNRESOLVED_DEPENDENCIES_VAR _unresolved
    CONFLICTING_DEPENDENCIES_PREFIX _conflict
    PRE_EXCLUDE_REGEXES "^api-ms-" "^ext-ms-"
    POST_EXCLUDE_REGEXES "[/\\\\][Ww][Ii][Nn][Dd][Oo][Ww][Ss][/\\\\]"
)

# A DLL found in more than one place (the copy a previous build left in DEST, and the original): use the original.
foreach(_name IN LISTS _conflict_FILENAMES)
    foreach(_candidate IN LISTS _conflict_${_name})
        get_filename_component(_candidate_dir "${_candidate}" DIRECTORY)
        get_filename_component(_dest_dir "${DEST}" ABSOLUTE)
        if(NOT _candidate_dir STREQUAL _dest_dir)
            list(APPEND _resolved "${_candidate}")
            break()
        endif()
    endforeach()
endforeach()

foreach(_file IN LISTS _resolved EXTRA_DLLS)
    if(EXISTS "${_file}")
        file(COPY "${_file}" DESTINATION "${DEST}")
    endif()
endforeach()
if(QT_PLUGIN AND EXISTS "${QT_PLUGIN}")
    file(COPY "${QT_PLUGIN}" DESTINATION "${DEST}/platforms")
endif()

# Libraries the system provides (kernel32.dll and the like) are not copied. Report the other ones.
foreach(_missing IN LISTS _unresolved)
    if(NOT _missing MATCHES "^(KERNEL32|USER32|GDI32|ADVAPI32|SHELL32|OLE32|OLEAUT32|WS2_32|WINMM|IMM32|VERSION|SETUPAPI|CRYPT32|BCRYPT|COMDLG32|COMCTL32|OPENGL32|GLU32|MSVCRT|DWMAPI|UXTHEME|WINSPOOL|SHLWAPI|NETAPI32|USERENV|DNSAPI|IPHLPAPI|MPR|NTDLL|OLEACC|WTSAPI32|D3D9|DSOUND|HID|PSAPI|UCRTBASE|DINPUT8|DXGI)\\.[Dd][Ll][Ll]$")
        message(STATUS "Windows deploy: could not find ${_missing}")
    endif()
endforeach()
