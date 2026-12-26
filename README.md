<div align="center">

<img src="docs/images/banner.svg" alt="Cash Battle: the quiz show for your party" width="100%">

[![Linux](https://img.shields.io/badge/Linux-ready-23c268?style=for-the-badge&logo=linux&logoColor=white)](#-linux)
[![Windows](https://img.shields.io/badge/Windows-ready-2f7bff?style=for-the-badge)](#-windows)
[![Qt 6](https://img.shields.io/badge/Qt-6-41cd52?style=for-the-badge&logo=qt&logoColor=white)](https://www.qt.io)
[![MIT](https://img.shields.io/badge/license-MIT-f7c948?style=for-the-badge)](LICENSE)

### 🎉 Turn any party into a TV quiz show

**Teams bid money for a question. The winner answers. Right? They take the whole pool. Wrong? The pool grows.**

Made for parties by **[KoNaR](https://wefim.pwr.edu.pl/en/students/aktywnosc-studencka/scientific-circles/scientific-circle-konar)** 🤖, the students' robotics club at Wrocław University of Science and Technology.

[![Download for Windows](https://img.shields.io/badge/⬇_Download-Windows-2f7bff?style=for-the-badge)](https://github.com/X-Lemon-X/CashBattle/releases/latest/download/CashBattle-Setup.exe)
[![Download for Linux](https://img.shields.io/badge/⬇_Download-Linux-23c268?style=for-the-badge&logo=linux&logoColor=white)](https://github.com/X-Lemon-X/CashBattle/releases/latest/download/CashBattle-x86_64.AppImage)

[**🐧 Linux**](#-linux) · [**🪟 Windows**](#-windows) · [**🎮 How to play**](#-how-to-play) · [**📝 Your own questions**](#-write-your-own-questions)

</div>

---

## 📺 What the players see

Put it on a projector or a TV.

<div align="center"><img src="docs/images/players.gif" alt="A full round on the players screen: draw, bidding, question, hint, correct answer" width="90%"></div>

## 🎤 What the judge sees

The same round on your laptop. The yellow bar always says what to do next, and the answers stay secret.

<div align="center"><img src="docs/images/judge.gif" alt="The same round on the judge screen" width="90%"></div>

## ✨ Why it's fun

| | |
|---|---|
| 💰 **Real bidding** | Raise by 100, shut out your rivals, or go **all in** |
| 🖥️ **Two screens** | One for the crowd, one for the judge. **F11** fills the projector |
| 🎵 **Music questions** | Play a song, then ask about it |
| 💡 **Hints and black boxes** | Auction a fifty-fifty hint or a mystery prize |
| 👥 **2 to 5 teams** | Your names, your colors, your starting money |
| ↩️ **Undo everything** | Wrong key? Press **U** as many times as you need |
| 📝 **Questions in Notepad** | A plain text file. Mistakes are shown with the line number |
| 🌍 **Polish and English** | Switch with one click |

---

## 🐧 Linux

**Just play**

1. Download [**CashBattle-x86_64.AppImage**](https://github.com/X-Lemon-X/CashBattle/releases/latest/download/CashBattle-x86_64.AppImage). It is one file with everything inside, nothing to install.
2. Open a terminal in the download folder and type:

```bash
chmod +x CashBattle-x86_64.AppImage
./CashBattle-x86_64.AppImage
```

It works on Ubuntu 22.04 or newer, Debian 12 or newer, and current Fedora. The example questions appear in `Documents/CashBattle`.

**Or build it from the source (Ubuntu 24.04)**

```bash
git clone https://github.com/X-Lemon-X/CashBattle.git
cd CashBattle
./run.sh
```

The first time, `run.sh` asks for your password, installs Qt 6 and builds the game. After that it just opens.

<details>
<summary><b>🔧 Install and build by hand</b></summary>

**1. Install**
```bash
sudo apt install g++ cmake ninja-build libgl-dev \
  qt6-base-dev qt6-declarative-dev qt6-multimedia-dev \
  qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-layouts \
  qml6-module-qtquick-controls qml6-module-qtquick-templates qml6-module-qtquick-dialogs \
  qml6-module-qtquick-shapes qml6-module-qtqml-workerscript qml6-module-qt-labs-folderlistmodel \
  gstreamer1.0-plugins-base gstreamer1.0-plugins-good gstreamer1.0-pulseaudio
```

**2. Build**
```bash
cmake -S . -B build -G Ninja
cmake --build build
```

**3. Run**
```bash
./build/CashBattle
```

On another distribution, install Qt 6.4 or newer (base, declarative, multimedia), the GStreamer "good" plugins, CMake and Ninja. Then do steps 2 and 3.
</details>

## 🪟 Windows

**Just play**

1. Download [**CashBattle-Setup.exe**](https://github.com/X-Lemon-X/CashBattle/releases/latest/download/CashBattle-Setup.exe) and open it.
2. If a blue "Windows protected your PC" window appears, click **More info** → **Run anyway**. The program is not signed, so Windows does not know it.
3. Start **CashBattle** from the desktop.

It needs no administrator password. Don't want to install? Unzip [**CashBattle-windows-portable.zip**](https://github.com/X-Lemon-X/CashBattle/releases/latest/download/CashBattle-windows-portable.zip) and open `CashBattle.exe` in it. Keep all files from the folder together.

<details>
<summary><b>🔧 Install and build by hand</b></summary>

**1. Install** [Qt](https://www.qt.io/download-qt-installer) and choose in its installer:
- Qt 6.8 → **MinGW 64-bit**
- Additional Libraries → **Qt Multimedia** and **Qt Shader Tools**
- Tools → **MinGW**, **CMake** and **Ninja**

**2. Build.** Open **Qt 6.8 (MinGW)** from the Start menu, go to the project folder and type:
```bat
cmake -S . -B build -G Ninja
cmake --build build
cmake --install build --prefix dist
windeployqt --qmldir qml dist\CashBattle.exe
```

**3. Run** `dist\CashBattle.exe`. You can copy the whole `dist` folder to another computer.
</details>

---

## 🎮 How to play

<img src="docs/images/setup.png" alt="Setup screen" width="46%" align="right">

**Before the party**
1. Connect the projector and *extend* the display (Windows: **Win+P**).
2. Choose a question file and name the teams.
3. Click **Start the game** and press **F11**.

**Every round**
1. 🎰 **Enter** draws a category.
2. 💸 Every team pays 200. Teams shout, you press their key.
3. 🔨 **Enter**: sold! **Enter** again shows the question.
4. ✅ **A** correct: the team takes the pool. ❌ **D** wrong: the pool stays for the next round.

A team with less than 300 after a round is out. The richest team at the end wins. 🏆

<br clear="right">

### ⌨️ Keys

| Key | What it does |
|:---:|---|
| <kbd>Enter</kbd> | Next step |
| <kbd>Z</kbd> <kbd>X</kbd> <kbd>C</kbd> <kbd>V</kbd> <kbd>B</kbd> | Team 1–5 raises. If it already leads: shut out rivals, then all in |
| <kbd>A</kbd> / <kbd>D</kbd> | Correct / wrong |
| <kbd>H</kbd> | Hint: remove two wrong answers. Between rounds: auction a hint |
| <kbd>E</kbd> | Add money to the pool. Between rounds: auction a black box |
| <kbd>S</kbd> | Pause the clock or the music |
| <kbd>↑</kbd> <kbd>↓</kbd> | +100 / −100 |
| <kbd>P</kbd> | Penalty: take money from a team |
| <kbd>U</kbd> | Undo |
| <kbd>F11</kbd> / <kbd>F1</kbd> | Players screen on the projector / help |

Forgot a button? Hold the mouse over it.

---

## 📝 Write your own questions

Open Notepad, write, save as `.txt` (UTF-8). Done.

```
# Party food

? Which country does pizza Margherita come from?
+ Italy
- Greece
- Spain
- Argentina

# Music hits

? Which symphony is this from?
@ sounds/sound001.wav
+ 9
- 7
- 5
- 6
```

| Line starts with | Meaning |
|:---:|---|
| `#` | Category |
| `?` | Question |
| `+` | The correct answer |
| `-` | A wrong answer (always three) |
| `@` | Sound file, next to the question file (WAV is the safest) |
| `//` | Comment, ignored |

- Ready examples: [English](questions/example-en.txt), [Polish](questions/example-pl.txt), and a [big Polish set from a KoNaR party](questions/konar-pl.txt).
- Played questions are remembered and don't come back. **Clear used** on the setup screen brings them all back.
- Have an old `.que` file? Just choose it in the game. It becomes a new `.txt`.
- Check a file without opening the game: `./run.sh check my-questions.txt`

---

<details>
<summary><b>👩‍💻 For developers</b></summary>

| Path | What is there |
|---|---|
| `src/core` | Rules and question files, no windows |
| `src/app` | Settings, keys, clock, sound |
| `qml` | The two screens |
| `i18n` | Polish and English texts |
| `docs` | [How it works and why](docs/README.md) |
| `packaging` | The AppImage and the Windows installer |

Tests: `ctest --test-dir build --output-on-failure`

**New release:** push a tag, and GitHub builds and publishes the downloads by itself. It does not run the tests, so run them first.
```bash
git tag v2.0.0
git push origin v2.0.0
```
</details>

<div align="center">

**Made with 💛 and too much pizza by KoNaR** 🤖🍕

[MIT license](LICENSE) · based on the original CashBattle by Arkadiusz Mielczarek · fonts: Inter and DSEG (OFL)

</div>
