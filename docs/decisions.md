# Decisions

Newest first. One entry per decision: what, why, and where it is described.

## 2026-12-26 — No tests on GitHub

- **The GitHub build does not run the tests.** Why: requested by the owner. The `ui` test gets stuck on the Windows machine of GitHub and blocked the release. The tests stay in the project and are run by hand before a release.

## 2026-12-26 — Old app removed, party questions as examples

- **The folder `old/` is deleted.** Why: requested by the owner. The code stays in the git history (commit `66825b5`).
- **`questions/konar-pl.txt` holds the club's party questions as an example, without the questions about people.** Why: the owner wants the questions as examples, and the repository is public.

## 2026-12-26 — Downloads

- **GitHub Actions builds an AppImage and a Windows installer and publishes them in a release when a `v*` tag is pushed.** Why: requested by the owner, so people can download the app instead of building it.
- **The Windows installer is made with NSIS and installs without administrator rights.** Why: the game writes the list of used questions beside the question file, which is not allowed in `Program Files`. A single `.exe` without an installer would need a static build of Qt.
  → [app.md](knowledge/app.md#build-and-packages)

## 2026-12-26 — Answers visible to players

- **Players see the four answers together with the question.** Why: reported by the owner, players could not choose from answers they did not see. The old way stays as an option on the setup screen.
- **A hint removes two wrong answers.** Why: chosen while building, because a hint that shows the answers has no value when they are already visible. Not confirmed by the owner yet.
  → [app.md](knowledge/app.md#game-rules-game)

## 2026-12-26 — Plan accepted

- **C++17 with Qt 6, the new question format, and the defaults of Q1, Q3, Q4 and Q5.** Why: the owner approved the format and asked to build the app after seeing the plan and its defaults.
  → [0001](proposals/0001-rewrite.md)
- **Dark look, readable buttons with an explanation on each, and a short start guide.** Why: requested by the owner, because people forget how to run the app.
- ~~**All old files go to `old/`, including the old `.que` files.** Why: requested by the owner.~~ Superseded on 2026-12-26 by the removal of `old/`, see above.

## 2026-12-26 — GUI library

- **Qt may be used if it works easily on Linux and Windows** (answers Q2). Why: stated by the project owner. The plan now proposes C++ with Qt 6.
  → [0001](proposals/0001-rewrite.md#stack)

## 2026-12-26 — Scope of the rewrite

- **Move the old code to `old/` and write a new, similar app from scratch.** Why: requested by the project owner.
- **The new app runs on Linux and Windows.** Why: requested by the project owner.
- **Separate screens for the judge and for the players.** Why: requested by the project owner.
- **A new question file format that is easy to write by hand.** Why: requested by the project owner.
  → [0001](proposals/0001-rewrite.md) (the language is still a proposal)
