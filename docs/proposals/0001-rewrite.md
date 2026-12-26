# 0001 Rewrite from scratch

Status: done · Date: 2026-12-26

Implemented, see [app.md](../knowledge/app.md). Differences from the plan:
- F11 moves the players window to the second display by itself. On Wayland this is not tested.
- The old `.que` files were converted. `old/` was removed later, see [decisions](../decisions.md).
- The setup screen also converts old files, not only the command line.
- Interface texts are in JSON files, not Qt Linguist, so the language changes while the app runs.

## Problem
The app should be written again from scratch, run on Linux and Windows, have one screen for the judge and one for the players, and use a question file that is easy to write by hand. Current features: [old-app.md](../knowledge/old-app.md).

## Proposal

### Stack
C++17 with Qt 6 and CMake. Qt Quick (QML) for both windows, so they scale to any resolution. Qt Multimedia for sound, `QSettings` for settings, `QCommandLineParser` for arguments (Boost is no longer needed), Qt Test for tests. Fonts are built into the program (DSEG for digits, OFL license).

The lowest supported version is Qt 6.4, the one in Ubuntu 24.04. Windows builds use the Qt installer and `windeployqt`, which copies the needed DLLs next to the program. GitHub Actions builds both systems.

### Two screens
One program opens two windows. The computer uses the projector or TV as a second, extended display. The user drags the players window there and presses F11. This works the same on all systems; Wayland does not let an app position its windows, so the program does not choose the monitor itself.

The players window receives only public data, so it cannot show the correct answer by mistake.

### Question format
```
# Budowa

? Którego koloru kask zakłada kierownik budowy?
+ Biały
- Pomarańczowy
- Niebieski
- Czerwony

# Muzyka klasyczna

? Fragmentem której symfonii Beethovena jest "Oda do radości"?
@ sound001.wav
+ 9
- 7
- 5
- 6

// a comment
```
`#` category, `?` question, `+` correct answer, `-` wrong answer (three), `@` sound file. UTF-8, any text including `;` is allowed.

- Every mistake is reported with its line number. Nothing is dropped silently.
- The program never writes to the question file. Used questions go to a separate `<file>.used`, saved after every question. A question is recognised by its text, so editing the text makes it unused again.
- `cashbattle convert old.que new.txt` converts old files and lists the bad lines.
- `cashbattle check file.txt` validates a file and counts questions per category.

### Structure
```
src/core/     questions (format, converter, used list), game rules, undo; Qt Core only
src/app/      main, settings, models that connect the core to QML, sound
qml/          JudgeWindow.qml, PlayersWindow.qml
tests/
```
Undo stores a copy of the whole game state, including used questions. Random numbers can be seeded for tests.

### Changes compared with the old app
- A setup screen replaces most command line options: teams, money, colors, categories, chances, timer, language. Settings are saved.
- The judge screen shows large buttons with their keys and only the actions that are possible now.
- The roulette animation does not block the interface.
- The limitations in [old-app.md](../knowledge/old-app.md#known-limitations-as-of-2026-12-26) are fixed.
- The scripts `info`, `exclude`, `unused`, `set_as_unused` are replaced by `check` and the setup screen. JSON conversion is dropped.

### Milestones
| # | Work | Done when |
|---|---|---|
| 0 | Commit the pending change, move old code to `old/`, install Qt 6 packages | `old/` still builds |
| 1 | Two-window test program | works on Linux and Windows with a second display |
| 2 | Question format and converter | tests pass, all three own files convert |
| 3 | Game rules | tests for every rule in [old-app.md](../knowledge/old-app.md#game-rules-gengine) |
| 4 | Players screen | a full round is readable on the projector |
| 5 | Judge screen | a full game can be played |
| 6 | Sound, setup screen, Windows and Linux builds in GitHub Actions, README | test game on both systems |

### Work split
The main model writes the shared types and contracts first. Sonnet subagents write the modules (questions, game rules, two screens). Haiku writes only small functions with tests. The main model integrates and updates `docs/`.

### What moves to `old/`
`src/`, `inc/`, `CMakeLists.txt`, `scripts/`, `font/`, `sounds/`, `questionsPL/EN.*`, `todo.md`, `README.md`. `LICENSE` and `docs/` stay in the root. The untracked question files (`*.que`) go to `questions/`, because they are game content. `build/` can be deleted and built again.

## Alternatives
- **Rust with egui:** one executable and easy builds, but a new GUI library with open Wayland issues. Not chosen after the owner allowed Qt.
- **Rust with Qt (`cxx-qt`):** needs both the Rust and the Qt toolchains, so building on Windows gets harder.
- **Qt Widgets:** what the old app uses. Scaling to different screens is harder than in QML.
- **Players screen in a web browser:** can be added later, because the players screen only reads public data.
- **TOML or YAML for questions:** quotes and indentation make hand writing harder.

## Open questions
Q1 and Q3 to Q5 in [open-questions.md](../open-questions.md).
