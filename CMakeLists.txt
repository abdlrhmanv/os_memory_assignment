# =============================================================================
# TEAM CONTRACT — root CMakeLists.txt (memsim project)
# -----------------------------------------------------------------------------
# TOP-LEVEL BUILD: static library memsim + executable memory_sim + optional memsim_gui.
#
# Typical workflow:
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build -j
#   ./build/memory_sim
#
# Install / package: see README (cmake --install, cpack).
# g++ fallback without CMake: ./build.sh
#
# IF YOU ADD SOURCE FILES → update add_library / add_executable lists + README.
# =============================================================================

cmake_minimum_required(VERSION 3.14)

project(memsim
    VERSION 1.0.0
    DESCRIPTION "Segmentation memory simulator (First-Fit / Best-Fit)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type (Debug, Release, ...)" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

add_library(memsim
    src/memsim/memory_simulator.cpp
    src/memsim/memory_reporter.cpp
)

target_include_directories(memsim PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_options(memsim PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra>
)

add_executable(memory_sim src/main.cpp)
target_link_libraries(memory_sim PRIVATE memsim)

option(MEMSIM_BUILD_GUI "Build Qt6 graphical application memsim_gui" ON)
if(MEMSIM_BUILD_GUI)
    find_package(Qt6 QUIET COMPONENTS Core Widgets)
    if(Qt6_FOUND)
        add_subdirectory(gui)
    else()
        message(STATUS "Qt6 not found — skipping memsim_gui (install qt6-base-dev or set MEMSIM_BUILD_GUI=OFF)")
    endif()
endif()

install(TARGETS memory_sim RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(TARGET memsim_gui)
    install(TARGETS memsim_gui RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

install(FILES test_input.txt
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/memsim
    RENAME example_input.txt
)

install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
    "${CMAKE_CURRENT_SOURCE_DIR}/SUBMISSION_README.txt"
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/memsim
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/report_scenario_firstfit.txt")
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/report_scenario_firstfit.txt"
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/memsim)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/report_scenario_bestfit.txt")
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/report_scenario_bestfit.txt"
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/memsim)
endif()

set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_VENDOR "memsim")
set(CPACK_GENERATOR "ZIP;TGZ")
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/SUBMISSION_README.txt")
include(CPack)
