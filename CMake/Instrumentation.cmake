# Optional build instrumentation for the tests: sanitizers and code coverage. Both are off by default, so a normal
# build is not affected. They are meant for a separate build folder (they slow the code down and make it bigger):
#
#   cmake -S . -B build-asan -DBUILD_TESTS=ON -DENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
#   cmake -S . -B build-cov  -DBUILD_TESTS=ON -DENABLE_COVERAGE=ON
#
# The flags are added with add_compile_options() and the linker flags before the sources are added,
# so they apply to the engine, the installer and the tests alike. A sanitized and a covered build can't be combined.

option(ENABLE_SANITIZERS "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" OFF)
option(ENABLE_COVERAGE "Build with code coverage instrumentation (GCC/Clang). Disables optimization" OFF)

if(ENABLE_SANITIZERS AND ENABLE_COVERAGE)
    message(FATAL_ERROR "ENABLE_SANITIZERS and ENABLE_COVERAGE can't be used together. Use two build folders.")
endif()

if((ENABLE_SANITIZERS OR ENABLE_COVERAGE) AND NOT (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang"))
    message(FATAL_ERROR "ENABLE_SANITIZERS and ENABLE_COVERAGE need GCC or Clang.")
endif()

if(ENABLE_SANITIZERS)
    message(STATUS "Sanitizers enabled (address, undefined)")
    set(_vgears_san_flags -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
    add_compile_options(${_vgears_san_flags} -g)
    string(REPLACE ";" " " _vgears_san_flags_str "${_vgears_san_flags}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${_vgears_san_flags_str}")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} ${_vgears_san_flags_str}")
endif()

if(ENABLE_COVERAGE)
    message(STATUS "Coverage instrumentation enabled")
    add_compile_options(--coverage -O0 -g)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} --coverage")
endif()

# Adds the "coverage" target: runs the tests and writes an HTML report to <build>/coverage/index.html, plus a summary
# per folder on the console. Needs lcov and genhtml. Call it after the test programs are defined.
function(vgears_add_coverage_target)
    if(NOT ENABLE_COVERAGE)
        return()
    endif()
    find_program(VGEARS_LCOV lcov)
    find_program(VGEARS_GENHTML genhtml)
    if(NOT VGEARS_LCOV OR NOT VGEARS_GENHTML)
        message(WARNING "lcov and genhtml were not found, the coverage target is not available (apt install lcov)")
        return()
    endif()
    set(_info "${CMAKE_BINARY_DIR}/coverage.info")
    add_custom_target(coverage
        COMMAND ${VGEARS_LCOV} --zerocounters --directory ${CMAKE_BINARY_DIR} --quiet
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
        COMMAND ${VGEARS_LCOV} --capture --directory ${CMAKE_BINARY_DIR} --output-file ${_info}
            --ignore-errors mismatch,negative,gcov,source,inconsistent,unused --quiet
        COMMAND ${VGEARS_LCOV} --extract ${_info} "${CMAKE_SOURCE_DIR}/src/*" --output-file ${_info}
            --ignore-errors unused,inconsistent --quiet
        COMMAND ${VGEARS_GENHTML} ${_info} --output-directory ${CMAKE_BINARY_DIR}/coverage --quiet
            --ignore-errors inconsistent,source
        COMMAND ${VGEARS_LCOV} --summary ${_info} --ignore-errors inconsistent
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "Running the tests and generating the coverage report in ${CMAKE_BINARY_DIR}/coverage")
endfunction()
