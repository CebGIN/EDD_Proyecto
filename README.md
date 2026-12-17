# La Familia — Mafia Succession System

A terminal UI project for a data structures course: it models the succession rules of an
Italian mafia family using a **binary tree** and a **custom linked list** (`cde::LinkedList`),
with CSV persistence and an interactive TUI built on
[GuayabaTUIEngine](https://github.com/CebGIN/GuayabaTUIEngine) v1.4.0-alpha.

The application loads family members from `data/test_data.csv`, lets you inspect the
current succession line and the full hierarchy, edit any member, and persist changes back
to the CSV. Succession is evaluated automatically when the boss dies, is jailed, or
reaches age 70, following the project's six succession rules.

## Project Structure

```
data/
  test_data.csv              Sample family data (CSV)
src/
  main.cpp                   Entry point: loads CSV, builds tree, starts UI
  scenes/
    scenes.hpp               UI scenes built with GuayabaTUIEngine
  csvReader/
    csvReader.hpp/.cpp       CSV loading/saving and FamilyMember model
  mafiaFamily/
    mafiaTree.hpp/.cpp       MafiaTree and succession algorithm
  external/
    BinaryTree/              Generic binary tree used by MafiaTree
    CGINDE.hpp               Custom cde::LinkedList used by the business logic
CMakeLists.txt               CMake build (fetches GuayabaTUIEngine)
Makefile                     Convenience wrapper around CMake
compile.bat                  Windows CMake build helper
```

Business logic (`mafiaTree`, `csvReader`, `BinaryTree`, `CGINDE.hpp`) is kept separate from
the presentation layer in `src/scenes/scenes.hpp` and `src/main.cpp`. UI nodes used:
`Node`, `PanelContainer`, `NodeTextMatrix`, `Label`, `Button`, `LineEdit`, `ListView`, and
`Script` for keyboard shortcuts and focus handling.

## Build and Run

Requirements: CMake >= 3.16, a C++17 compiler (g++, clang++ or MSVC), and network access the
first time CMake configures the project (to fetch GuayabaTUIEngine). Run the binary from
the repository root, since the CSV path is relative.

### Linux / macOS

```bash
cmake -S . -B build
cmake --build build
./build/mafia_system
```

Or with the Makefile wrapper:

```bash
make        # configure + build
make run    # build + run from the repository root
make clean  # remove build/
```

### Windows

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\mafia_system.exe
```

`compile.bat` runs those CMake commands for you. With MinGW/Ninja the executable is
`build\mafia_system.exe`.

### Offline build (local GuayabaTUIEngine checkout)

```bash
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_GUAYABATUIENGINE=/path/to/GuayabaTUIEngine
cmake --build build
```

## Using the App

The main menu offers five actions, usable with a mouse click, `Tab` + `Enter`, or the number
keys `1`-`5`:

1. **View succession line** — shows members in pre-order (alive members; the current boss is
   highlighted).
2. **View full tree** — indented hierarchy with `[BOSS]`, `[MUERTO]` and `[CARCEL]` markers.
3. **Modify member** — type a member ID and press `Enter` or click **Buscar**; edit name,
   last name, gender, age, dead and jail flags, then **GUARDAR CAMBIOS Y VOLVER** applies
   `MafiaTree::updateMember()` (which triggers automatic succession when required).
4. **Save changes to CSV** — writes the current tree back to `data/test_data.csv`.
5. **Exit**.

In list and detail scenes, `M` (or `Esc`) returns to the main menu; lists scroll with the
mouse wheel or arrow keys when focused, and `Tab` moves focus between controls.

## Status Notes

- Migrated from the legacy header-only `GuayabaConsoleEngine` to the current
  **GuayabaTUIEngine** library (`v1.4.0-alpha`, pulled via CMake `FetchContent`). The old
  engine headers were removed.
- `src/external/CGINDE.hpp` is **kept intentionally**: it provides the custom
  `cde::LinkedList` required by the project's data-structure constraints and used by the
  unchanged business logic; it is not part of the old UI engine.
- Compiled binaries and object files are no longer tracked; see `.gitignore`. Build with
  CMake (or `make`) instead.
- Data path is `data/test_data.csv` (moved from `bin/test_data.csv`).

## Resumen en Español

Sistema de sucesión de una familia mafiosa implementado con un árbol binario propio y una
lista enlazada propia (`cde::LinkedList`). La interfaz de terminal fue migrada del motor
antiguo `GuayabaConsoleEngine` a **GuayabaTUIEngine v1.4.0-alpha** (obtenido por CMake
`FetchContent`), conservando intacta la lógica de negocio (`mafiaTree`, `csvReader`, reglas
de sucesión). Los binarios y objetos compilados ya no se versionan; los datos de prueba
están en `data/test_data.csv`. Compilar y ejecutar desde la raíz del proyecto:

```bash
cmake -S . -B build
cmake --build build
./build/mafia_system
```

La interfaz permite ver la línea de sucesión, ver el árbol completo, modificar un miembro
(disparando la sucesión automática cuando corresponde) y guardar los cambios al CSV.
