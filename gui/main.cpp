// =============================================================================
// TEAM CONTRACT — READ BEFORE MODIFYING (CSE / OS — MEMORY SEGMENTATION LAB)
// -----------------------------------------------------------------------------
// THIS FILE IS THE ONLY SUPPORTED APPLICATION ENTRY POINT FOR THE Qt GUI.
//
// WHAT THIS PROGRAM DOES:
//   - Constructs QApplication and MainWindow: same memsim::MemorySimulator logic as
//     the CLI, with forms for holes / allocate / deallocate and a text log + bar view.
//
// BUILD / RUN:
//   - Build target memsim_gui with CMake (see README). Typical run:
//         ./build/memsim_gui
//   - On Linux, install Qt6 dev/runtime packages if plugins are missing (README).
//
// QT / PLATFORM (LINUX TEAMS):
//   - Unlike some PySide layouts, this C++ binary usually links system Qt; if you see
//     “Could not load platform plugin”, set QT_QPA_PLATFORM=xcb or install qt6-wayland
//     per your session — document fixes in README if you add env bootstrap elsewhere.
//   - Do NOT add heavy logic here: keep main() to QApplication + MainWindow + exec().
//
// IF YOU CHANGE STARTUP OR WINDOW CLASS → UPDATE README “GUI” section.
// =============================================================================

#include "main_window.hpp"  // MainWindow + applyMemsimApplicationStyle

#include <QApplication>  // QApplication: event loop and platform integration

int main(int argc, char* argv[]) {  // Qt GUI entry; argv for platform plugins etc.
    QApplication app(argc, argv);  // Parse Qt args; own global Qt state

    QApplication::setApplicationName(QStringLiteral("memsim_gui"));  // visible app name
    QApplication::setOrganizationName(QStringLiteral("memsim"));  // org for QSettings namespace

    app.setStyle(QStringLiteral("Fusion"));  // predictable look for cross-platform QSS
    applyMemsimApplicationStyle(&app);  // dark theme: background, buttons, inputs

    MainWindow window;  // construct main UI and simulator wiring
    window.show();  // display top-level window
    return app.exec();  // run event loop until quit; propagate exit code
}  // end main
