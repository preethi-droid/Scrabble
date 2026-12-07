# Criss-Crosswords (a Scrabble game in C++)

A Scrabble game for 2 to 4 players on one computer (you pass the keyboard and mouse around).
It is written fully in C++ and uses the SFML library to draw the window.

---

## 1. What is in the folder

```
scrabble/
├── CMakeLists.txt      the build instructions
├── README.md           this file
├── assets/             optional extras (word list, font)
└── src/
    ├── main.cpp            starts the game, reads the player names
    ├── Position.hpp        a board coordinate (row, col)
    ├── Tile.hpp            one letter tile
    ├── TileBag.hpp         the bag of 100 tiles
    ├── Grid.hpp            a reusable 2D grid (template)
    ├── Square.hpp          the board squares (plain, double letter, triple word...)
    ├── Board.hpp           the 15x15 board
    ├── Dictionary.hpp      checks if a word is real
    ├── Player.hpp          the base "player" class
    ├── Players.hpp         human player, computer player, player factory
    ├── MoveTypes.hpp       small data types (Placement, MoveResult)
    ├── Moves.hpp           play / pass / exchange as objects
    ├── MoveGenerator.hpp   finds all legal words (used by the computer)
    ├── Strategy.hpp        how the computer picks (best word / any word)
    ├── Observer.hpp        listeners for game events (move list, terminal log)
    ├── Game.hpp/.cpp       the rules of the game
    └── GameWindow.hpp/.cpp the window, drawing and mouse/keyboard
```

If your downloaded files are all in one folder, make the `src` and `assets` folders and move
the files into them like the picture above. The build will not work otherwise.
You do not need to change `CMakeLists.txt`: the new files are headers, so nothing extra has to be listed.

---

## 2. How the code is organised (the OOP part)

The code is split into small classes, each with one job.

| Class | Its job, in plain words |
|---|---|
| `Tile` | One tile. Knows its letter and points. Can be a blank. |
| `TileBag` | Holds the 100 tiles, mixes them, hands them out. |
| `Grid<T,R,C>` | A fixed-size 2D table that can hold anything. The board uses it twice. |
| `Square` | A board square. Each kind answers "what bonus do I give?" in its own way. |
| `Board` | The grid of squares and tiles. |
| `Dictionary` | Loads a word list and answers "is this a real word?" |
| `Player` | The base class: name, score, rack. |
| `HumanPlayer`, `ComputerPlayer` | The two kinds of player. |
| `Move` | One kind of turn: `PlayWordMove`, `PassMove`, `ExchangeMove`. |
| `MoveStrategy` | How a computer chooses: `GreedyStrategy` or `RandomStrategy`. |
| `Game` | The referee. Checks moves, counts points, switches turns, ends the game. |
| `GameWindow` | Everything you see and click. It never decides rules, it just asks `Game`. |

Because the rules (`Game`) and the picture (`GameWindow`) are separate, you can change how it
looks without breaking how it plays.

### OOP ideas used, and where to find them

| Idea | Where |
|---|---|
| **Inheritance** | `Square` has many child classes (`TripleWordSquare`...). `Player` has `HumanPlayer` and `ComputerPlayer`. There is even a middle layer: `WordPremiumSquare`, `LetterPremiumSquare`. |
| **Polymorphism** | `Game` scores a tile with `square.wordMultiplier()` and never checks which square type it is. `Game` asks a player for `chooseMove()` and a human or a computer answers in its own way. `Move::execute()` does a different thing for play, pass and exchange. |
| **Abstract classes / pure virtual functions** | `Square`, `Player`, `Move`, `MoveStrategy`, `GameObserver` cannot be created on their own. |
| **Encapsulation** | Data is private. For example `Board` hides its grid and only offers `occupied()`, `tileAt()`, `place()`. |
| **Abstraction** | `GameWindow` only knows the public face of `Game`. |
| **Composition** | `Game` has a `Board`, a `TileBag` and players. `ComputerPlayer` has a strategy. |
| **Templates** | `Grid<T, Rows, Cols>`. |
| **Operator overloading** | `Position` (`+ - * == <`), `Tile` (`==`, printing with `<<`), `Player` (`<` compares scores), `Grid` (`grid(r,c)`), `MoveResult` (`if (result)`). |
| **Function overloading** | `Board::occupied(row, col)` and `Board::occupied(Position)`. |
| **Rule of five / deep copy** | `Board` copies itself properly using `Square::clone()`. |
| **RAII** | `ScopedPlacement` in `Game.cpp` puts tiles on the board and always takes them off again. |
| **Smart pointers** | `unique_ptr` and `shared_ptr` are used instead of `new` / `delete`. |
| **Static members** | `Tile::pointValue()`, `Player::created()`. |
| **Exceptions** | `Game` throws if there are not 2 to 4 players. `Grid` throws on a bad index. |
| **`override`, `final`, `[[nodiscard]]`, `const`** | Used throughout. |

Design patterns:

| Pattern | Where |
|---|---|
| **Factory** | `makeSquare()` builds the right square. `PlayerFactory::create()` builds the right player from a name. |
| **Command** | Every turn is a `Move` object. |
| **Strategy** | `GreedyStrategy` and `RandomStrategy` are swappable ways to choose. |
| **Template Method** | `MoveStrategy::choose()` fixes the steps, the child classes only fill in `select()`. |
| **Observer** | `Game` announces events. `HistoryLog` (the move list) and `ConsoleLogger` listen. |

---

## 3. What you need to install

You need three things: a C++ compiler, CMake, and the SFML library **version 2.5 or 2.6**.
(SFML 3 will not work, because it changed a lot.)

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install build-essential cmake libsfml-dev
```

Optional but recommended for nicer text: `sudo apt install fonts-liberation`

### Windows

1. Install **Visual Studio 2022 Community** and tick "Desktop development with C++".
2. Download **SFML 2.6.1 (Visual C++ 17, 64-bit)** from sfml-dev.org and unzip it to `C:\SFML-2.6.1`.

### macOS

```bash
brew install cmake sfml@2
```

---

## 4. Build and run

### Ubuntu / macOS

```bash
cd scrabble
cmake -S . -B build
cmake --build build
./build/scrabble
```

### Windows (open "Developer PowerShell for VS 2022")

```powershell
cd scrabble
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DSFML_DIR=C:/SFML-2.6.1/lib/cmake/SFML
cmake --build build --config Release
```

Then copy these three files from `C:\SFML-2.6.1\bin` into `build\Release`, next to `scrabble.exe`:
`sfml-graphics-2.dll`, `sfml-window-2.dll`, `sfml-system-2.dll`

Run it from the `scrabble` folder (not from inside `build`):

```powershell
.\build\Release\scrabble.exe
```

### Choosing players

Add names after the program name. You can give 2 to 4 players. Each one can be a person or a computer:

```bash
./build/scrabble Alice Bob            # two people
./build/scrabble Alice cpu            # you against the computer
./build/scrabble Alice cpu:Hal        # same, but the computer is called Hal
./build/scrabble Alice cpu-easy       # an easier computer
./build/scrabble Alice Bob cpu -v     # three players, and print every move in the terminal
```

| You type | You get |
|---|---|
| `Alice` | a human called Alice |
| `cpu` or `cpu:Name` | a computer that plays the best-scoring word it can find |
| `cpu-easy` or `cpu-easy:Name` | a computer that plays any legal word at random |
| `-v` | also prints each move in the terminal |

With no names it uses "Player 1" and "Player 2" (both human), exactly as before.

The computer needs a word list to find words (see the Dictionary section). Without one it just swaps tiles or passes.
It waits about a second before it plays, so you can follow what it did. The move appears in the box on the right.
For a quicker computer, build in Release mode: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`.

---

## 5. How to play

1. At the start of each turn the rack is hidden, so the next player can't peek.
   Click the rack to reveal your tiles.
2. Click a tile on your rack. It lifts up.
3. Click a square on the board to put it there. Do this for each tile in your word.
4. Changed your mind? Click a tile you placed to pick it back up, or press **Recall** to take all of them back.
5. The panel on the right shows your score for the word as you build it.
   If something is wrong (for example "Not in dictionary"), it tells you in red.
6. Press **Play word** (or the Enter key) to lock it in.

### Buttons

| Button | What it does |
|---|---|
| Play word | Plays the tiles you placed. Only works when the move is valid. |
| Recall | Takes all your placed tiles back to the rack. |
| Shuffle | Mixes up the order of your rack. |
| Pass | Skips your turn. |
| Exchange | Throws back your whole rack and draws new tiles (needs at least 7 tiles left in the bag). Counts as your turn. |

### Blank tiles

There are 2 blank tiles. They are worth 0 points but can be any letter.
After you put one on the board, type the letter you want it to be.
Press Esc to cancel.

---

## 6. The rules the game checks

- All your tiles must be in one straight line, either across or down, with no gaps.
- The first word must cover the star in the middle, and must be at least 2 letters.
- Every later word must connect to tiles already on the board.
- Every word you make, including the little ones crossing your main word, must be in the dictionary.
- Single-letter "words" are not allowed.

### Scoring

- Each tile has points (E = 1, Q = 10, and so on).
- **2L / 3L** squares double or triple that one letter.
- **2W / 3W** squares double or triple the whole word.
- Bonus squares only count the turn a tile is first put on them.
- Blanks are always worth 0, even on a bonus square.
- Using all 7 of your tiles in one turn gives a **50 point bonus**.

### When the game ends

The game ends when either:
- the bag is empty and one player uses their last tile, or
- every player passes (or exchanges) two times in a row.

At the end, each player loses points equal to the tiles left on their rack.
If someone used all their tiles, they get those points added.
The highest score wins.

---

## 7. Dictionary

The game looks for a word list in this order:

1. `assets/words.txt`
2. `words.txt`
3. `/usr/share/dict/words`
4. `/usr/share/dict/american-english`

A word list is just a text file with one word per line. For proper Scrabble words, download a
Scrabble list (TWL, SOWPODS or ENABLE) and save it as `assets/words.txt`.

On Ubuntu you can get a basic one with `sudo apt install wamerican`.
That list has some names and odd words in it, so a real Scrabble list is better.

If no list is found, the game still works but **accepts every word**.
The panel tells you how many words were loaded.

---

## 8. Fonts

The game uses a serif font. It tries these in order: `assets/font.ttf`, then common fonts on your system
(Liberation Serif, Noto Serif, Georgia, Times, DejaVu Serif).

Want a nicer look? Download a free font you like (EB Garamond, Cormorant Garamond or Libre Caslon
from Google Fonts), rename it to `font.ttf`, and put it in the `assets` folder.

---

## 9. Changing the look

Everything visual is in `src/GameWindow.cpp`.

- **Colours:** the list of `const sf::Color` lines near the top. Change the numbers (red, green, blue from 0 to 255).
- **Tile tilt:** in `drawTile`, find `jr * 1.1f`. Make the number bigger for more wobble, or `0` for perfectly straight tiles.
- **Window size and layout:** the numbers at the top (`kCell`, `kBoardX`, `kPanelX` and so on).

After changing anything, run `cmake --build build` again.

---

## 10. If something goes wrong

| Problem | Fix |
|---|---|
| CMake says it cannot find SFML | SFML is not installed, or it is version 3. Install version 2.5 or 2.6. On Windows, check the `-DSFML_DIR` path. |
| "No font found" | Install a font (`sudo apt install fonts-liberation`) or put one at `assets/font.ttf`. |
| Windows says a DLL is missing | Copy the three `sfml-...-2.dll` files next to `scrabble.exe`. |
| Compile errors about missing files | Check that every file is inside `src/` and none were renamed (like `Game (1).cpp`). |
| A real word is rejected | Your word list does not contain it. Use a proper Scrabble word list. |
| A made-up word is accepted | No word list was found. See section 7. |
| The window does not open over SSH | SFML needs a screen. Run it on the computer directly. |
| Text looks too wide | Install `fonts-liberation`, or use your own font in `assets/font.ttf`. |

---

Have fun!
