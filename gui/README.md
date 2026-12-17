# BLINK

A Qt interface for the 12 games in this project. The original game files, `BoardGame_Framework.h` and `main.cpp` are unchanged, so the console version still works as before.

## Requirements

- Qt 6 (or Qt 5.15), **Widgets** module only
- CMake 3.16 or newer
- A C++17 compiler

Fonts and icons are included. No other libraries are needed.

## Run on Mac

```bash
brew install qt cmake
cmake -S . -B build && cmake --build build
open build/Blink.app
```

Or open the folder in CLion, choose `Blink` in the run menu and press Run.

## Run on Windows with MSYS2

Open the **MSYS2 MINGW64** window and run once:

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-qt6-base mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
```

Then, inside the project folder (the one with `CMakeLists.txt`):

```bash
cmake -S . -B build -G Ninja
cmake --build build
./build/Blink.exe
```

Start the program from the same window so it can find the Qt files.

## Run from Qt Creator

Open `CMakeLists.txt` with File > Open File or Project, choose a kit, then press Run.

## Run on Linux

```bash
sudo apt install qt6-base-dev cmake g++
cmake -S . -B build && cmake --build build
./build/Blink
```

## Extra file

Word Hunt reads `dic.txt` from next to the program, where CMake copies it. If the file is missing, a built-in copy is used.

## Controls

| Where | How |
|---|---|
| Choose a game | Mouse or arrow keys |
| Start | "Start game", Enter, or double-click a game |
| Board | Mouse, or arrow keys and Enter |
| Word Hunt and Sum 15 | Type the letter or number |
| Go back | Esc |
| Full screen | F11 |

## Code layout

| File | Role |
|---|---|
| `core/GameCatalog` | Game data: name, description, how to win |
| `core/GameSelection` | Chosen game and opponent, and the start request |
| `core/GameSession` | What the screen needs from a running game |
| `core/EngineSession` | Connects `GameSession` to `bgf::GameEngine` |
| `core/GameSessionFactory` | Creates the game and its players |
| `core/AppSettings` | Saved settings |
| `ui/HomeScreen`, `EyeCreature`, `GamePod` | The eye and the ring of games |
| `ui/GamePanel` | Game details and buttons |
| `ui/PlayScreen`, `BoardView`, `TokenPad` | The play screen |
| `ui/Theme` | Colours, fonts and glow |
| `ui/MainWindow` | Connects the parts |

Nothing in `core` knows about the interface.

### Adding a game

1. Add a value to `GameId` in `GameInfo.h`.
2. Add its data in `GameCatalog.cpp`.
3. Create it in `GameSessionFactory.cpp`.
4. Draw its icon in `GameIcon.cpp`.
5. Add the game's `.cpp` file to `CMakeLists.txt`.

## Fonts

Handjet (a static version, named Blink Display here) and IBM Plex Sans Arabic, both under the SIL Open Font License included in `assets/fonts`.
