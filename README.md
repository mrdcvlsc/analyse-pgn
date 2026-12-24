# analyse-pgn

![ci](https://github.com/mrdcvlsc/analyse-pgn/actions/workflows/ci.yml/badge.svg)

A simple chess game PGN file analyser for the command-line terminal.

apgn is made for complete games: games played from the standard starting position through to the last move, as they are recorded from real matches. Other kinds of PGN games, such as positions set up with `SetUp`/`FEN` tags, are not what apgn is designed for. Its move numbers (in messages and in flags like `--analyse-start-on-move`) always count from the first move in the game.

This program will generate an `analyzed-<original-pgn-filename>.pgn` file, and an `analyzed-stats-<original-pgn-filename>.json` from a pgn file, next to the original file (e.g. `game.pgn` gives `analyzed-game.pgn` and `analyzed-stats-game.json`). A complete game has its moves and a result (`1-0`, `0-1`, `1/2-1/2` or `*`); other games are left out with a warning. Files of an earlier run are replaced once the new ones are complete.

The `analyzed-<original-pgn-filename>.pgn` will contain the following:

- a per-move variation showing the engine's best move, its score and how the game would continue, whenever the move played was not the best move. apgn searches the move played and the engine's best move separately, and the searches are not always consistent: when the move played scores better than the engine's own move, it gets the best-move label and no variation is written.

- per-move comment on how good or bad the move was compared to the engine's best move (list sorted by best to worst). The difference is measured in centipawns (100 centipawns = 1 pawn). apgn turns off the contempt of engines that have it (Stockfish 11 does), which would score a position higher for the player who is to move. The second label of a pair is used instead of the first when the position is losing, i.e. its score is below -115 (`DISADVANTAGE` or `LOSING`).
  1. **`brilliant !!!` or `accurate !!!`**
        - `brilliant !!!` - indicates that the move is the best move (or forces mate at least as fast as the engine's best move, or avoids a mate that the engine's own move walks into).
        - `accurate !!!` - the move is the best move, but the player is still in a losing position (also used for the best defence when the player is getting mated).
  2. **`excellent !!` or `accurate !!`**
        - `excellent !!` -  indicates that the move is one of the top moves (less than 10 centipawns worse than the best move).
        - `accurate !!` - the move was one of the top moves, but the player is still in a losing position.
  3. **`good !` or `questionable ?`**
        - `good !` - indicates that the move is decent, not a bad move (less than 35 centipawns worse than the best move).
        - `questionable ?` - the move was decent, but the player is still in a losing position.
  4. **`inaccurate ?`** - the move is 35 to 70 centipawns worse than the best move.
  5. **`mistake ??`** - the move is 70 to 140 centipawns worse than the best move.
  6. **`mistake ???`** - the move is 140 to 222 centipawns worse than the best move (also used when the player gets mated sooner than with the best defence).
  7. **`missed !?? | blunder !??`** - the move is 222 or more centipawns worse than the best move.
        1. `missed` is when a player failed to find the best move that gives a very large advantage (missed win), but the player's score is still 0 or better. Also used for a forced mate that is slower than the engine's, or for missing a forced mate while the score is still 0 or better.
        2. `blunder` is a losing move that is highly likely to cause the player to lose at the end. Also used for a move that allows a forced mate.
  
- per-move comment on what is the current status of the player (list sorted by best to worst).
  1.  **`WINNING`** (score above +150, or a forced mate for the player) - means that the ***advantage*** is so great the chance of ***winning*** is very high, as long as you don't blunder badly or play many inaccurate moves.
  2.  **`ADVANTAGE`** (+116 to +150) - slightly better than the opponent.
  3.  **`UNCERTAIN`** (-115 to +115) - means that the position is still equal; anything could happen.
  4.  **`DISADVANTAGE`** (-150 to -116) - slightly worse than the opponent.
  5.  **`LOSING`** (score below -150, or the player is getting mated) - means that the ***disadvantage*** is so great the chances of ***losing*** are very high, as long as the other side does not blunder badly or play many inaccurate moves.

- per-move comment showing the `CP:<value>` (centipawn value, from the point of view of the player who made the move: positive is good for them) or the `MATE_IN:<n>` (forced checkmate in n moves; negative when the player is the one getting mated).
  
Example Comment:

- `brilliant !!! WINNING CP:276` - the `brilliant !!!` part indicates you found the best move, `WINNING` indicates the position after the move is winning with a 2.76 pawn (CP:276) advantage.
- `mistake ?? WINNING CP:162` - the `mistake ??` part indicates your move is not one of the good moves; you lose some advantage, but your position is still `WINNING` with a 1.62 pawn (CP:162) advantage.
- `missed !?? ADVANTAGE CP:147` - the `missed !??` part indicates that there was a winning move you didn't find and missed a larger advantage; the `ADVANTAGE` part indicates that you still have a slight advantage despite the missed opportunity.

### **Choosing what is annotated, and how**

**Fewer annotations.** `--min-loss` leaves the near-best moves alone: with `--min-loss 0.50`, a move that is less than half a pawn worse than the engine's best move gets no comment, no score and no best-move variation at all. That includes the best move itself, which loses nothing, so its `brilliant !!!` or `accurate !!!` label (and its `$1` with `--move-symbols`) is left out too. Moves involving a forced mate are always annotated. The statistics are not affected by it.

**Stopping early.** `--stop-at-score` stops once a game is decided: with `--stop-at-score 2.00`, as soon as a move's score reaches +2 or -2 pawns, or the player who just moved has a forced mate, apgn stops analysing that game and prints which move it stopped on (the score in that message is from White's point of view). A mate the player missed does not stop the analysis, and neither does a move that allows the opponent a mate: the opponent can still miss it, and if they play it, apgn stops on their move. The move that reached the score is annotated as usual, unless `--min-loss` leaves it out, and the remaining moves are written without comments. Each game in the file is analysed until it reaches the limit on its own, and the statistics count only the analysed moves.

#### **Standard NAGs instead of words**

With `--move-symbols std`, the assessment is written as standard NAGs right after the move instead of apgn's words, so other programs can read it: an inaccuracy that still leaves White winning is written `1. e4 $6 $18 { CP:260 }`. The best-move variation keeps only its score, without apgn's wording: `1. e4 $6 $18 { CP:260 } (1. d4 { CP:320 })`. `--move-symbols both` writes the NAGs and keeps all of apgn's words. The best move gets `!`, inaccuracies, mistakes and blunders get the usual `?!`, `?` and `??`, and the moves in between get no glyph:

| apgn label | NAG |
|---|---|
| `brilliant !!!`, `accurate !!!` (the best move; in a losing position it may only be the best defence) | `$1` (!) |
| `excellent !!`, `accurate !!`, `good !`, `questionable ?` | none |
| `inaccurate ?` | `$6` (?!) |
| `mistake ??`, `mistake ???`, `missed !??` | `$2` (?) |
| `blunder !??` | `$4` (??) |

The position status becomes a position NAG. apgn's status is from the moving player's point of view, while position NAGs are always from White's, so it is converted:

| status | white to move | black to move |
|---|---|---|
| `WINNING` | `$18` (+-) | `$19` (-+) |
| `ADVANTAGE` | `$16` (+/-) | `$17` (-/+) |
| `UNCERTAIN` | `$10` (=) | `$10` (=) |
| `DISADVANTAGE` | `$17` (-/+) | `$16` (+/-) |
| `LOSING` | `$19` (-+) | `$18` (+-) |

The best-move variation is given no NAGs, and the statistics keep using apgn's labels.

#### **Standard eval tags instead of CP: text**

With `--eval-format std`, a move's score is written as the `[%eval ...]` tag that lichess, chessbase and scid read, at the start of the move's comment: `1. e4 { [%eval 0.25] excellent !! UNCERTAIN }`. `--eval-format both` writes the tag and apgn's own text. A centipawn score becomes pawns with two decimals, and a forced mate becomes `#` and a number of moves (`[%eval #3]`). Like lichess, the tag is the evaluation of the position after the move: a move that starts a mate in 3 (apgn's `MATE_IN:3`) is followed by `[%eval #2]`, and the move that delivers mate gets no tag, since the game is over.

`[%eval]` values are from White's point of view, while apgn's `CP:`/`MATE_IN:` are from the moving player's, so the sign is flipped for black's moves: `CP:-30` on a black move is written as `[%eval 0.30]`. The best-move variation carries a tag of its own, and the statistics keep using centipawns from the moving player's point of view.

With both flags set to `std`, the output has no apgn wording at all, for example `1. e4 $1 $10 { [%eval 0.30] } (1. d4 { [%eval 0.30] })`.

The `analyzed-stats-<original-pgn-filename>.json` file will contain, for every game, its pgn tags and, for every analysed player (a color left out with `--player` is not listed):
- `move_stats` - how many of the player's moves got each label (`brilliant !!!`, `excellent !!`, ..., `blunder !??`).
- `accuracy` - a number from 0 to 1 representing the accuracy of the moves the color played throughout the whole game (1 means every move was `brilliant !!!`; each label has a weight, e.g. `excellent !!` 0.98, `accurate !!!` 0.80, `blunder !??` 0.01).
- `centipawns` - the score of each of the player's analysed moves (0 for moves that lead to a forced mate).

## The resulting Analyzed pgn is recommended to be loaded on chess GUIs for better visualization like the following mentioned below:

- [Chess Arena](http://www.playwitharena.de/)
- [ingram-braun.net - online-pgn-viewer](https://ingram-braun.net/erga/online-pgn-viewer/)
- [chess.com](https://www.chess.com/analysis)
- [chesstempo.com](https://chesstempo.com/pgn-viewer/)

---------------------------

## Build Support
  - c++ standard: `>= C++23`.
  - Windows: `MinGW Makefile` + `gcc/g++` & `cmake v3.28+`.
  - Linux `gcc/g++ or clang/clang++` + `Makefile` (available by default in ubuntu flavors) and `cmake v3.28+`.
  - The Boost (1.89) and glaze libraries are downloaded automatically by CMake the first time you configure the project, so an internet connection is needed for that.

## Possible Weird Errors That Could Happen

- when a third-party executable is not allowed/trusted in your system, for example the `pgn-extract.exe` or `stockfish.exe` (`pgn-extract` or `stockfish` for ubuntu/linux), the program might fail to run because of permission issues.

    use the `chmod` command in ubuntu to allow programs to read, write and execute process, e.g. `chmod +x bin/engines/stockfish bin/pgn-extract/pgn-extract`.

- when something is wrong with the command line (an invalid flag value, a pgn file that does not exist, output files that cannot be written), or the chess engine does not start, apgn prints `error: ...` and exits with status 1 before it analyses anything.

- after that, a failure does not stop the run. apgn names what went wrong, saves everything it finished, and exits with status 1 at the end:
    - a game that pgn-extract cannot read (an illegal move in it, say), or a game without a result, is left out. A double forfeit (`0-0`) counts as a game without a result.
    - a game whose analysis fails, because the chess engine stops or does not answer for two minutes, is left out, and the engine is started again for the next game. When it fails three times in a row apgn gives up on the remaining games.
    - an analysed game that pgn-extract rejects while writing the analysed pgn file is missing from that file.

- when you run apgn twice at the same time on the same pgn file, the run that ends last writes the files that stay. Each file is complete, but the pgn and the statistics can come from different runs.

- only the moves of the game itself are analysed. Comments, NAGs and variations in the file are ignored, so a file apgn has already analysed can be analysed again.

## For Developers

For developers who want to work on this project, install `clangd` in your system and vscode too, **config** with `-DCMAKE_BUILD_TYPE=Debug` and **build** with `--config Debug` using cmake to generate the `compile_commands.json` file in the `build` folder to enable clangd (lsp) auto-complete in vscode (for developers on windows, don't forget to use the `-G "MinGW Makefiles"`).

### **Windows Release Build**

```
git clone https://github.com/mrdcvlsc/analyse-pgn.git

cd analyse-pgn

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -G "MinGW Makefiles"

cmake --build build --config Release
```

### **Ubuntu/Linux Release Build**

```
git clone https://github.com/mrdcvlsc/analyse-pgn.git

cd analyse-pgn

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++

cmake --build build --config Release
```

The build puts `apgn` in `build/dist/`, together with everything it needs: `bin/pgn-extract`, `bin/engines`, a sample game and the license. apgn looks for the `bin` folder next to its own executable, so keep them together when you copy it somewhere else.

The `Makefile` wraps the same commands: `make` (configure and build in `build/`, `CMAKE_CONFIG=Release` by default; `make TARGET=windows` on Windows), `make test` (run the tests) and `make package` (create the release `.zip` in `build/`).

### **Creating a release**

Set the new version in `project(apgn VERSION ...)` in `CMakeLists.txt`, then create a GitHub release whose tag is that version with a `v` in front (`v2.1.0`). The `ci` workflow builds and tests every archive and adds them to the release; it fails when the tag and the version of apgn differ.

### **Running the tests**

```
ctest --test-dir build -C Debug --output-on-failure                # every test
ctest --test-dir build -C Debug -L regression --output-on-failure  # only the bug regression tests
ctest --test-dir build -C Debug -L unit --output-on-failure        # only the unit tests
```

The unit tests are in `tests/unit/unit_tests.cpp` (target `unit_tests`). They call apgn's functions directly (everything but `main()` is in the library target `apgn_core`), without pgn-extract: the analysis of a game with a stand-in for the engine, the move assessment, the texts apgn writes, and what it reads from the engine and pgn-extract. The engine wrapper is tested with `fake_engine`, see below.

The sample analysis test (`run_apgn_sample`) analyses a copy of `pgn_samples/first.pgn` in `build/sample/`, so its output files stay out of the source tree; `check_sample_outputs` checks them.

The regression tests are in `tests/regression/`: one `test_*.cmake` script per fixed bug, registered with CTest automatically (helpers are in `tests/regression/common.cmake`). Tests that need exact engine scores use a small scripted UCI engine, `tests/regression/fake_engine.cpp`, which CMake builds next to apgn (target `fake_engine`). Scripts named `test_posix_*.cmake` are skipped on Windows (they need `make` or POSIX locales). CI runs every test for debug and release builds.

-------------------------------------------

## The ```--help``` menu

**Flags:**

```
--engine [PATH] - path to the UCI chess engine executable
                  used for the analysis.
        default: <apgn folder>/bin/engines/stockfish[.exe] (stockfish 11)

--player [both|white|black] - the player whose moves are analysed.
        default: both

--min-loss [N] - do not annotate a move that is less than N pawns worse
                 than the engine's best move; a move involving a
                 forced mate is always annotated.
        allowed: 0.00 to 10.00 pawns, up to two decimals
        default: 0.00 pawns (annotate every analysed move)

--stop-at-score [N] - stop analysing a game once its score reaches +N or
                      -N pawns, or the player who moved has a forced
                      mate; the moves after it are left unannotated.
        allowed: 0.01 to 100.00 pawns, up to two decimals
        default: off (analyse every move)

--move-symbols [std|apgn|both] - how to write the move assessment:
                                 standard NAGs, apgn's own words, or both.
        default: apgn

--eval-format [std|apgn|both] - how to write the score of a move: a
                                standard [%eval] tag, apgn's own text,
                                or both.
        default: apgn

--analyse-start-on-move [N] - the first move that is analysed, the
                              moves before it are left unannotated.
        allowed: 0 to 10000
        default: 0 (0 and 1 are both the first move)

--analyse-until-move [N] - the last move that is analysed.
        allowed: 1 to 10000
        default: 1000 (every move of any real game)

--depth [N] - how deep the chess engine searches: a larger number
              gives a better analysis, but takes more time.
        allowed: 1 to 100
        default: 11

--threads [N] - how many threads the chess engine uses. More threads are
                faster, up to the number of threads the CPU has. An
                engine can allow fewer.
        allowed: 1 to 1024
        default: ~75% of the CPU's threads

--hash-size [N] - the size of the chess engine's hash table, in megabytes
                  (MB). An engine can allow less.
        allowed: 1 to 33554432
        default: 850
```

apgn exits with an error when a value is outside the allowed range, or when it does not know a flag. The words that `--player`, `--move-symbols` and `--eval-format` take can be in any letter case.

Only files with a `.pgn` extension (in any letter case, e.g. `GAME.PGN`) are treated as pgn files; other arguments are ignored with a warning. On Windows, names with characters outside the system's code page need Windows 10 version 1903 or later.

**Defaults Flag values** - if a flag is not specified, the default value will be used.

## Analyse a pgn game

### **Example 1** - Using Default Values:

    apgn myGame1.pgn myGame2.pgn


### **Example 2** - Using Custom Values:

    apgn --player black --threads 4 myGame1.pgn myGame2.pgn

    # NOTE: these examples will use the custom values for the specified flags
    #      and use the default values for the unspecified flags.

------------------------------

## how to use analyse-pgn in windows (Non-Developers)

**Installation Part**

1. **Download** the pre-compiled program from the [latest release](https://github.com/mrdcvlsc/analyse-pgn/releases/latest): `release-apgn-windows-g++.zip` (on Linux: `release-apgn-linux-g++.zip` or `release-apgn-linux-clang++.zip`; the `debug-` archives are debug builds)
2. **Move** and **Extract** the file where you want to put it permanently (keep the `bin` folder next to `apgn`, it contains the chess engine and pgn-extract)

3. **Add path** of _analyse-pgn_ to your **Environment Variables**. below are some tutorial on how to do this:

- [example1 - From Microsoft](https://docs.microsoft.com/en-us/previous-versions/office/developer/sharepoint-2010/ee537574(v=office.14)#:~:text=To%20add%20a%20path%20to%20the%20PATH%20environment%20variable&text=In%20the%20System%20dialog%20box,to%20Path%20and%20select%20it.)
- [example2 - Architect Ryan's Blog](https://www.architectryan.com/2018/03/17/add-to-the-path-on-windows-10/)
- [example3 - From Aseem Kishore](https://helpdeskgeek.com/windows-10/add-windows-path-environment-variable/)

**Running The Program** (you can skip the steps 1, 2 & 3 (Installation Part) after you have done it once)

4. **Copy** the filepath of the _.pgn_ file you want to analyse

5. **Open** the command line terminal **CMD**

6. **Follow the format** and **Paste** the pgn's path that you copied to **analyse** the game

**Command Format :**
  - **```apgn --player white /PATH/GAME.pgn```** or

  - **```apgn --player <white/black/both> --analyse-start-on-move <Positive-Number> --depth <Positive-Number>  --threads <Positive-Number>  /PATH/GAME1.pgn /PATH/GAME2.pgn```**
  
you can pass as many pgn file you want to the program


### example:

let us say for you have downloaded a pgn from one of your online games where you have played as the white piece
... let's call that pgn file **yourChessGame.pgn** and you want to analyse it.

to do that you need to input the command below in your **CMD**

```
apgn C:/Users/%USERNAME%/Downloads/yourChessGame.pgn --player white
```

_the command above will analyse **yourChessGame.pgn** file in the downloads folder for the player color white, this will produce another pgn file called **analyzed-yourChessGame.pgn**, this is the pgn file that contains comments for each move on how well you did, and what is the best move for that turn, It will also produce another file called **analyzed-stats-yourChessGame.json**, this will contain statistical information of your moves._

load **analyzed-yourChessGame.pgn** on chess GUI's like [Chess Arena](http://www.playwitharena.de/) and [PGN Viewer](https://chesstempo.com/pgn-viewer/) to better visualize your moves.
