# =============================================================================
# TEAM CONTRACT — gui/CMakeLists.txt
# -----------------------------------------------------------------------------
# Defines target memsim_gui (Qt6 Widgets + static memsim library).
#
# WIN32_EXECUTABLE: hide console window on Windows when double-clicking the .exe.
# AUTOMOC: required because MainWindow uses Q_OBJECT.
#
# IF YOU ADD .cpp/.hpp FILES HERE → list them in add_executable(...) below.
# =============================================================================

set(CMAKE_AUTOMOC ON)

add_executable(memsim_gui
    main.cpp
    main_window.cpp
    membar_widget.cpp
    output_window.cpp
)

if(WIN32)
    set_target_properties(memsim_gui PROPERTIES WIN32_EXECUTABLE ON)
endif()

target_link_libraries(memsim_gui PRIVATE
    Qt6::Core
    Qt6::Widgets
    memsim
)
