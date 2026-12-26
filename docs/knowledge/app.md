# App (`src/`, `qml/`)

CashBattle 2: C++17 and Qt 6 (Quick, Multimedia). One program with two windows, for the judge and for the players. Needs Qt 6.4 or newer.

## Modules
| Path | What it does |
|---|---|
| `src/core/questions.*` | question file parser, converter for old `.que` files, list of used questions |
| `src/core/game.*` | rules as a state machine, undo; no window, sound or clock |
| `src/core/texts.*` | texts from `i18n/pl.json` and `i18n/en.json` |
| `src/app/setup.*` | everything on the setup screen, saved with `QSettings` |
| `src/app/game_controller.*` | connects the rules to the windows: keys, texts, clock, music, draw animation |
| `src/app/main.cpp` | start, and the `check` and `convert` commands |
| `qml/Main.qml` | both windows, F1, F11, key handling |
| `qml/PlayersView.qml` | the players screen, also used as the preview on the judge screen |

`src/core` uses only Qt Core, so the tests run without a display.

## Game rules (`Game`)
The rules are those of the [old app](old-app.md#game-rules-gengine), with these differences:
- 2 to 5 teams. Bidding is blocked when the leader is all in or nobody else has more money than the bid.
- The game also ends when no team has 300 or more. In the old code the game would get stuck there (from reading it, not tested).
- A question counts as used when it is shown (a music question: when the music starts). Undo gives it back.
- The four answers are shown together with the question (`optionsWithQuestion`, on by default). `H` then removes two wrong answers. With the option off, `H` shows the four answers, as in the old app.
- Undo restores the whole `GameState`. Actions that are not possible do nothing and are not stored for undo.

A new action needs: an entry in `Action`, `Game::can()` and `Game::apply()`, a row in `actionTable()` in `game_controller.cpp`, texts in both languages (`action.*`, `action.*.about`, `help.action.*`) and an `ActionButton` in `JudgePage.qml`.

## What the players see
`PlayersView` gets only `GameController::publicView()`. The correct answer is not in it. The four options are mixed and not marked. The judge sees the letter of each answer. The judge data is in `judgeView()`.

## Question file
Format: see the [README](../../README.md#-write-your-own-questions). A question with any mistake is left out and reported with its line. A question is identified by the SHA-1 of its category and text, so moving it keeps it used, and editing it makes it new.

`<file>.used` is written with `QSaveFile` after every question. If it cannot be written, the judge screen shows a warning.

## Displays
F11 moves the players window to the first display that the judge window is not on, and makes it full screen. With one display it fills that one. Keys work in both windows.

## Build and packages
`run.sh` installs the Ubuntu 24.04 packages, builds in `build/` and starts the app.

`.github/workflows/build.yml` runs for a `v*` tag, a pull request, or when started by hand on the Actions page. It does not run the tests (see [decisions](../decisions.md)). Only a tag publishes a release, with these three files:

| File | Made by | Notes |
|---|---|---|
| `CashBattle-x86_64.AppImage` | `packaging/build-appimage.sh` | 50 MB, Qt 6.8.3 inside |
| `CashBattle-Setup.exe` | `packaging/windows-installer.nsi` | 34 MB, installs for the current user in `%LOCALAPPDATA%\Programs\CashBattle` |
| `CashBattle-windows-portable.zip` | the `release` job | 50 MB, the same files without an installer |

- The AppImage is built in an Ubuntu 22.04 container, because it does not start on systems with an older glibc than the build system. The script also runs locally, the command is at its top. The tools it downloads have fixed versions and checksums.
- An AppImage is read-only. So `Setup::findExampleFile()` copies the examples to `Documents/CashBattle` when their folder is not writable. It never overwrites a file there.
- The installer does not overwrite files in `questions/`, and uninstalling leaves that folder.
- The AppImage contains only the X11 window plugin. On Wayland it needs XWayland (not tested).
- Only `example-*.txt`, `konar-pl.txt` and `sounds/` are packaged. Other files in `questions/` may be private.
- The Windows build uses MinGW, because its runtime is three DLLs in the folder. A Visual C++ build needs a separate runtime installer.
- The programs are not signed, so Windows shows a warning at the first start.

## Qt 6.4 pitfalls
- Without the GStreamer plugins, creating `QMediaPlayer` crashes. `run.sh` installs them.
- QML files need `QT_RESOURCE_ALIAS` so they are next to the generated `qmldir`. Otherwise the `Theme` singleton is not found and the app hangs at start.
- An inline component (`component X: ...`) used from another file crashes when it has a `background` or a `Behavior`. Sometimes only on a later click. So every shared control has its own file.
- The QML module must not have the same name as the program, because both create a build entry.

## Tests
`ctest --test-dir build`: `questions` (27 cases), `game` (every rule, plus 300 random games that check that money never goes below zero and the game never gets stuck), `texts` (both languages have the same keys, every text used in QML exists), `ui` (opens the real windows without a display, clicks every switch, number and judge button, plays a round with keys; about 13 s because it waits for tooltips).

