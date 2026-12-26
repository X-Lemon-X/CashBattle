# Project log

Chronological record of meetings and work sessions, newest first.
Each entry: what happened, decisions, and next steps. Details live in the
linked pages; this file is the short version.

---

## 2026-12-26 — New app built

**Done**
- Moved the old app to `old/` (branch `rewrite-qt6`).
- Built the new app → [app.md](knowledge/app.md), start guide in the [README](../README.md).
- Converted the three own question files to `questions/`.

**Decisions** → [decisions.md](decisions.md): plan accepted.

**Found**
- Four Qt 6.4 pitfalls → [app.md](knowledge/app.md#qt-64-pitfalls).
- The own question files repeat some questions with different answers. The app keeps the first one.

**Checked** (in containers)
- Ubuntu 24.04 with Qt 6.4.2: `run.sh` from a clean system, 57 tests, full rounds with keys and mouse, music, F11 with two simulated displays.
- Windows version cross-compiled with Qt 6.8.3 (MinGW): 57 tests and the start of a round under Wine.
- Not checked: real Windows, a real projector, Wayland.

**Fixed after the first run by the owner**
- Every on/off switch on the setup screen crashed the app (Qt 6.4) → [pitfalls](knowledge/app.md#qt-64-pitfalls). Added the `ui` test, which clicks them all.
- Players now see the four answers with the question.

**README and downloads**
- New README with GIFs of both screens (`docs/images/`, recorded with neutral demo questions).
- Release workflow, AppImage and Windows installer → [app.md](knowledge/app.md#build-and-packages).
- Checked: the AppImage starts on Ubuntu 22.04 and 24.04, Debian 12 and Fedora 45 (containers). The installer installs, updates and uninstalls under Wine. Windows tests: 66 passed under Wine. The workflow passes `actionlint`, but has not run on GitHub yet.
- Removed `old/`. Added `questions/konar-pl.txt`, made from the three own files without repeats and without questions about people.
- Local packages used to include every file from `questions/`, also the private ones. Fixed.

- First run on GitHub: the Ubuntu and AppImage jobs passed. The Windows job got stuck in the `ui` test. Probable cause, not proven: the test drew with the graphics card on a machine without a display. It now draws in software, as in the Wine check, and every test has a limit of 120 s.

**Next**
- Check that the Windows job passes on GitHub, then push the tag again. The download links in the README work only after the first release.
- Try the app on the real projector.
- Decide which version of the repeated questions to keep.

## 2026-12-26 — Knowledge base set up

**Done**
- Created the knowledge base in [`docs/`](README.md) and the
  [`inbox/`](../inbox/README.md) for source documents (git-ignored).

- Studied the old app → [old-app.md](knowledge/old-app.md).
- Wrote the rewrite plan → [0001](proposals/0001-rewrite.md).

**Decisions** → [decisions.md](decisions.md): scope of the rewrite; Qt is allowed, the plan changed from Rust to C++ with Qt 6.

**Found**
- The old parser silently drops badly formed lines (20 of 84 in one file).
- Qt 6.4.2 base packages are installed on the development machine; the QML and Multimedia packages are available.

**Next**
- ~~Owner reviews the plan.~~ Done, see the entry above.
