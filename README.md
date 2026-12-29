# Maze Path Validator

A C++ console application that generates solvable 2D mazes of custom dimensions and validates player movement sequences from Start (`S`) to End (`E`).

## Idea
The goal is to create an interactive terminal-based maze validator where users pick their own grid size (from `2x2` up to `20x20`) and navigate from the top-left Start point (`S`) to the bottom-right End point (`E`) using `WASD` move sequences. Every step is checked in real time so players cannot pass through walls or leave the grid, while the updated map and move history stay clearly visible.

## Task Requirements

Represent the maze with a 2D array containing walls (`1`), open paths (`0`), Start (`S`) and End (`E`)

Define maximum maze dimensions (`20x20`) as a constant global variable

Provide a `switch`-driven menu with 6 options:
  1. Generate new maze (same dimensions)
  2. Change maze size
  3. Input and validate path (`W`, `A`, `S`, `D`)
  4. Show current position
  5. Show path history
  6. Quit

Implement separate functions for maze generation and path validation

Validate all user inputs (dimensions, menu options and movement keys)

Display the updated maze after each valid move and track the total move count

Format output clearly with distinct walls and paths

Document the code with a description, implementation details and output screenshots in a PDF report

## What Was Used

**Language:** C++ (C++11 or later)

**Standard Libraries:** `<iostream>`, `<iomanip>`, `<string>`, `<sstream>`, `<cctype>`, `<cstdlib>`, `<random>`, `<queue>` and `<utility>`

**Core Concepts:** Static 2D arrays, global constants, `struct` state management (`PlayerState`), modular functions with one-line comments above each, `switch` menu loop, Mersenne Twister (`mt19937`) random generation and Breadth-First Search (BFS)

## How It Was Solved

**Solvable Maze Generation (`generateMaze` & `isMazeSolvable`):** Starts with a wall-filled grid, carves a random corridor from `(0, 0)` to `(rows - 1, cols - 1)` and randomly opens about 45% of remaining walls to add branches and dead ends. The carved corridor guarantees a path from `S` to `E`; BFS is an extra safety check in case the generation logic is changed later (so the retry loop should never be needed in practice). Explicit dimension bounds checks (`2`–`20`) also prevent buffer-overrun warnings (C6386).

**Step-by-Step Path Validation (`validatePath`):** Processes each character in the `WASD` sequence sequentially, checking outer boundaries and `[1]` wall collisions before updating coordinates. Valid moves increment `moveCount`, append to `history`, mark visited cells and immediately redraw the maze.

**Defensive Input & EOF Handling (`readValidatedInt` & `readValidatedMoves`):** Reads full lines with `getline()` and parses integers through `istringstream` to reject letters, trailing characters and out-of-range numbers without breaking the input stream. If input closes (`Ctrl+Z` on Windows or `Ctrl+D` on Linux/macOS), both functions call `exit(0)` so the program exits cleanly instead of looping infinitely. Movement input accepts both uppercase and lowercase `WASD` keys and ignores spaces.

**Readable Console UI (`displayMaze`, `showCurrentPosition`, `showPathHistory`):** Groups player tracking into a `PlayerState` struct and renders labeled rows/columns (`R0`, `C0`), distinct wall blocks (`[1]`), visited trails (`.`), live open-direction hints, replay options after winning and plain-English step feedback.
