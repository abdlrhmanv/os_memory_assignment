# Segmentation memory simulator

Console simulator (`memory_sim`) for variable-size segments with **First-Fit** and **Best-Fit**, plus an optional **Qt 6** GUI (`memsim_gui`). Includes atomic rollback when a process cannot be placed entirely.

## Requirements

- **C++17** compiler (`g++`, `clang++`, or MSVC)
- **CMake** 3.14+
- **Qt 6** (Widgets) — optional, only for `memsim_gui` (`sudo apt install qt6-base-dev` on Debian/Ubuntu/Mint)

## Configure & build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Artifacts (single-config generators, e.g. Ninja/Makefiles):

- `build/memory_sim` — CLI
- `build/memsim_gui` — GUI, if Qt was found

Disable the GUI:

```bash
cmake -S . -B build -DMEMSIM_BUILD_GUI=OFF
cmake --build build -j
```

## Install (staging / deployment)

```bash
cmake --install build --prefix ./install
```

Executables are under `install/bin/`. Example input is installed under `install/share/memsim/`.

## Package (ZIP for submission / LMS)

After a successful **Release** build:

```bash
cmake --build build
cd build && cpack -G ZIP
```

On multi-config generators (Visual Studio), use e.g. `cpack -G ZIP -C Release`.

Produces a ZIP under `build/` named like **`memsim-1.0.0-Linux-x86_64.zip`** (OS/arch in the name). It includes **`bin/memory_sim`**, **`bin/memsim_gui`** (if built), **`share/memsim/`** with `README.md`, **`SUBMISSION_README.txt`**, `example_input.txt`, and report scenario files when present.

**Windows `.exe`:** CPack on Linux packs **Linux** binaries. For a real `.exe`, build the same project on Windows (CMake + MSVC or MinGW + Qt) and zip `build/Release/*.exe` or run `cpack` there — see **`SUBMISSION_README.txt`** in the repo.

## Run

```bash
./build/memory_sim < test_input.txt
./build/memsim_gui   # optional GUI
```

## Clangd / IDE (Qt headers)

If **`src/memsim/*.cpp`** shows `'memsim/...' file not found` or `std::ostream` as `int`, your **`build/compile_commands.json` is probably stale**. Delete `build/` and re-run CMake, or rely on the repo **`.clangd` + `compile_flags.txt`** (no `CompilationDatabase` by default so a bad DB cannot override includes).

If `gui/*.cpp` shows errors like `'QMainWindow' file not found`, either:

1. Configure with CMake **with Qt6 found**, then point clangd at the database (from the project root):

   `ln -sf build/compile_commands.json .`  

   Restart the language server / IDE.  

2. Or rely on the extra Qt paths in [`.clangd`](.clangd) (Debian/Ubuntu/Mint-style locations). If Qt is installed elsewhere, adjust the `PathMatch: gui/` fragment or run:

   `pkg-config --cflags-only-I Qt6Widgets` and merge those `-I` lines into `.clangd`.

## Helper script

- `./build.sh` — CMake build (or `g++` CLI-only fallback if CMake is missing).
- `./build.sh package` — configure, build, then `cpack -G ZIP` into `build/` (requires `cpack`).

## GitHub

Create an empty repo on GitHub, then (replace `USER` / `REPO`):

```bash
git remote add origin https://github.com/USER/REPO.git
git push -u origin main
```

`*.docx` is ignored by default (local reports often contain IDs). Remove that line from `.gitignore` if you want Word files in the repo.
