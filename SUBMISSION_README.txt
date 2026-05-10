memsim — segmentation memory simulator (submission bundle)
==========================================================

WHAT IS IN THIS ARCHIVE (after you run CPack / install, layout may vary)
-------------------------------------------------------------------------
  • memory_sim     — console simulator (First-Fit / Best-Fit)
  • memsim_gui     — optional Qt 6 GUI (only if it was built on the machine that created the zip)
  • example_input.txt — sample stdin for the CLI
  • report_scenario_*.txt — optional scripted runs for your report (if included)

LINUX / macOS — run the CLI
---------------------------
  From the directory that contains the `memory_sim` binary:

    chmod +x memory_sim
    ./memory_sim < example_input.txt

  Or interactive:

    ./memory_sim

  GUI (if present):

    chmod +x memsim_gui
    ./memsim_gui

WINDOWS — you need a Windows-built .exe
-----------------------------------------
  A zip built on Linux contains Linux binaries, not .exe files.

  On a Windows PC (with CMake + MSVC or MinGW + optional Qt 6):

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

  Then submit (or zip) for example:

    build\Release\memory_sim.exe
    build\Release\memsim_gui.exe   (if Qt was found)

  If your course requires a single .exe link (Google Drive etc.), upload the
  Windows build produced on Windows — cross-building Qt GUI from Linux is
  possible but not covered here.

SOURCE CODE
-----------
  Your full grade usually includes the project folder (this repo). Attach the
  ZIP from CPack as the “executable deliverable” plus source/PDF per LMS rules.
