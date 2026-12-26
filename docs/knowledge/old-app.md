# Old app (C++/Qt 5, version 1.0.2)

The previous CashBattle program: a game-show system based on "Awantura o Kasę". The sources were removed from the project on 2026-12-26. They are in the git history: `git show 66825b5:old/src/main.cpp`. Paths on this page starting with `old/` refer to that commit. Replaced by the [new app](app.md). It uses Qt 5 (Widgets, Multimedia) and Boost. This page lists what the rewrite must cover.

## Windows
- **Players window** (`GameWindow`): three team panels (current bid, balance, team color, highlight of the leading team), answer timer, pool, category, question, four answer options, optional question number.
- **Judge window** (`OperatorPanel`): list of states, buttons with keyboard shortcuts, a small copy of the players window, and the question with the correct and wrong answers.

## Game rules (`GEngine`)
- Three teams, 5000 each by default.
- A round starts with a draw: black box, tip for sale, or a question of a random category. The category is shown after a roulette animation.
- Before bidding, the judge can add money to the pool in steps of 100.
- Bidding: each team that has at least 200 pays 200. Bids go up in steps of 100. The judge can raise or lower the leading bid, but not below the previous highest bid + 100. Pressing the leading team's key again jumps to the other teams' total money (va banque levels).
- Bidding is blocked when a team is all in, or has bid at least the total money of the middle team.
- After "sold" the question appears. A musical question plays its sound first.
- Answering: 60 s timer that can be paused. Nothing happens at 0. `H` shows four options in random order and restarts the timer. The judge can take money from the answering team and give it back (100 per step).
- Correct answer: the team gets the pool. Wrong answer: the pool carries over.
- After a question, a team with less than 300 drops to 0.
- Tip and black box are auctions: the winner pays, the others get their money back.
- Penalty mode: the judge takes money from any team and can return it.
- Undo of earlier steps.
- The game ends when no questions are left.

## Keys
| Key | Action |
|---|---|
| Enter | go to the next step |
| Z, X, C | team 1, 2, 3 |
| Up, Down | +100 / -100 (bid, pool or balance) |
| A, D | correct / wrong answer |
| H | show options; force a tip auction between rounds |
| E | extra pool; force a black box between rounds |
| P | penalty mode |
| S | start or stop the timer |
| U | undo |

## Command line options (`old/src/main.cpp`)
`-i` input file, `-o` output file, `-l` PL/EN, `-m` mirror team order, `-q` question number, `-s` and `-p` window scales, `-f` tip chance (default 10 %), `-b` black box count and chance (default 0 0), `-t` answer time, `-1 -2 -3` team name, colors and money, `-e` no musical questions, `-P` sound folder, `-I` and `-E` include or exclude categories, `-F` keep file order, `-d` dry run.

## Question file (`*.que`)
One question per line, split by `;`: category, question, correct answer, three wrong answers, sound name, used flag (0/1). Used questions are written to the output file when the program exits.

## Scripts (`old/scripts/`)
`info`, `exclude`, `unused`, `set_as_unused`, `que2json`, `json2que`, `flashcards` (PDF through LaTeX).

## Known limitations (as of 2026-12-26)
Measured with `CashBattle -d` (dry run):
- Lines with a missing or wrong `;` are dropped without any message. `Plik_pytaniakonariada.que`: 64 of 84 question lines loaded. `pytanka_edit.que`: 36 of 38. `Pytania_konariada_smieszne.que`: 60 of 60.

From reading the code, not tested:
- The same path for `-i` and `-o` would empty the question file, because the output is truncated before the input is read.
- Used flags are saved only on normal exit.
- Undo does not restore the list of used questions (`GStateSnap`), so an undone question can appear twice in the output.
- The roulette animation blocks the user interface for about 3 s.
