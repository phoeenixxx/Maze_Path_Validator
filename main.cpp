#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <utility>

using namespace std;

// Global constants for maze dimensions (maximum 20x20)
const int MAX_SIZE = 20;
const int MIN_SIZE = 2;

// Tracks player coordinates, move count, route history and visited tiles
struct PlayerState {
    int row = 0;
    int col = 0;
    int moveCount = 0;
    string history;
    bool reachedEnd = false;
    bool visited[MAX_SIZE][MAX_SIZE]{};

    // Resets player tracking data back to the Start (S) position
    void reset() {
        row = 0;
        col = 0;
        moveCount = 0;
        history.clear();
        reachedEnd = false;
        for (int r = 0; r < MAX_SIZE; r++) {
            for (int c = 0; c < MAX_SIZE; c++) {
                visited[r][c] = false;
            }
        }
        visited[0][0] = true;
    }
};

// Converts a WASD character into its full direction name
string moveName(char move) {
    switch (move) {
    case 'W': return "UP";
    case 'A': return "LEFT";
    case 'S': return "DOWN";
    case 'D': return "RIGHT";
    default:  return "";
    }
}

// Reads and validates a whole number within [minVal, maxVal]; exits on EOF
int readValidatedInt(const string& prompt, int minVal, int maxVal) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            exit(0);
        }

        istringstream iss(line);
        int value = 0;
        char extra = '\0';

        if ((iss >> value) && !(iss >> extra) && value >= minVal && value <= maxVal) {
            return value;
        }

        cout << "  -> Please enter a whole number from "
            << minVal << " to " << maxVal << ".\n";
    }
}

// Reads a non-empty sequence of W, A, S and D moves; exits on EOF
string readValidatedMoves() {
    string line;
    while (true) {
        cout << "  Enter your move(s) (example: SDD or s d d): ";
        if (!getline(cin, line)) {
            exit(0);
        }

        string cleaned;
        bool valid = true;

        for (size_t i = 0; i < line.size(); i++) {
            unsigned char ch = static_cast<unsigned char>(line[i]);
            if (isspace(ch)) {
                continue;
            }

            char move = static_cast<char>(toupper(ch));
            if (move == 'W' || move == 'A' || move == 'S' || move == 'D') {
                cleaned += move;
            }
            else {
                valid = false;
                break;
            }
        }

        if (valid && !cleaned.empty()) {
            return cleaned;
        }

        cout << "  -> Only W (Up), A (Left), S (Down), and D (Right) are allowed.\n";
    }
}

// Lists all non-wall directions open from the player's current tile
string getOpenDirections(const char maze[MAX_SIZE][MAX_SIZE], int rows, int cols,
    int row, int col) {
    string options;
    if (row - 1 >= 0 && maze[row - 1][col] != '1') {
        options += "[W] Up  ";
    }
    if (col - 1 >= 0 && maze[row][col - 1] != '1') {
        options += "[A] Left  ";
    }
    if (row + 1 < rows && maze[row + 1][col] != '1') {
        options += "[S] Down  ";
    }
    if (col + 1 < cols && maze[row][col + 1] != '1') {
        options += "[D] Right  ";
    }
    return options.empty() ? "None" : options;
}

// Extra BFS safety check confirming a path exists from S to E
bool isMazeSolvable(const char maze[MAX_SIZE][MAX_SIZE], int rows, int cols) {
    bool seen[MAX_SIZE][MAX_SIZE]{};
    queue<pair<int, int>> q;

    if (maze[0][0] == '1' || maze[rows - 1][cols - 1] == '1') {
        return false;
    }

    seen[0][0] = true;
    q.push({ 0, 0 });

    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };

    while (!q.empty()) {
        int r = q.front().first;
        int c = q.front().second;
        q.pop();

        if (r == rows - 1 && c == cols - 1) {
            return true;
        }

        for (int i = 0; i < 4; i++) {
            int nr = r + dr[i];
            int nc = c + dc[i];
            if (nr >= 0 && nr < rows && nc >= 0 && nc < cols &&
                !seen[nr][nc] && maze[nr][nc] != '1') {
                seen[nr][nc] = true;
                q.push({ nr, nc });
            }
        }
    }

    return false;
}

// Carves a guaranteed corridor from S to E, opens extra branches and double-checks with BFS
void generateMaze(char maze[MAX_SIZE][MAX_SIZE], int rows, int cols,
    PlayerState& player, mt19937& rng) {
    if (rows < MIN_SIZE || rows > MAX_SIZE || cols < MIN_SIZE || cols > MAX_SIZE) {
        return;
    }

    uniform_int_distribution<int> coinFlip(0, 1);
    uniform_int_distribution<int> percent(0, 99);

    for (int attempt = 0; attempt < 10; attempt++) {
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                maze[r][c] = '1';
            }
        }

        int curR = 0;
        int curC = 0;
        maze[curR][curC] = '0';

        while (curR < rows - 1 || curC < cols - 1) {
            if (curR == rows - 1) {
                curC++;
            }
            else if (curC == cols - 1) {
                curR++;
            }
            else if (coinFlip(rng) == 0) {
                curR++;
            }
            else {
                curC++;
            }
            maze[curR][curC] = '0';
        }

        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                if (maze[r][c] == '1' && percent(rng) < 45) {
                    maze[r][c] = '0';
                }
            }
        }

        maze[0][0] = 'S';
        maze[rows - 1][cols - 1] = 'E';

        if (isMazeSolvable(maze, rows, cols)) {
            break;
        }
    }

    player.reset();
}

// Draws the formatted maze grid, status bar, map key and visited trail
void displayMaze(const char maze[MAX_SIZE][MAX_SIZE], int rows, int cols,
    const PlayerState& player) {
    string border(static_cast<size_t>(cols * 5 + 1), '-');

    cout << "\n  Status: You are at Row " << player.row << ", Col " << player.col
        << "  |  Goal (E): Row " << (rows - 1) << ", Col " << (cols - 1)
        << "  |  Moves: " << player.moveCount << "\n\n";

    cout << "       ";
    for (int c = 0; c < cols; c++) {
        string colLabel = "C" + to_string(c);
        cout << setw(4) << colLabel << " ";
    }
    cout << "\n      +" << border << "+\n";

    for (int r = 0; r < rows; r++) {
        string rowLabel = "R" + to_string(r);
        cout << "  " << setw(3) << rowLabel << " | ";

        for (int c = 0; c < cols; c++) {
            char cell = maze[r][c];
            if (r == player.row && c == player.col) {
                if (cell == 'S') {
                    cout << "(S)  ";
                }
                else if (cell == 'E') {
                    cout << "(E)  ";
                }
                else {
                    cout << "(P)  ";
                }
            }
            else if (cell == '1') {
                cout << "[1]  ";
            }
            else if (cell == 'S') {
                cout << " S   ";
            }
            else if (cell == 'E') {
                cout << " E   ";
            }
            else if (player.visited[r][c]) {
                cout << " .   ";
            }
            else {
                cout << " 0   ";
            }
        }
        cout << "|\n";
    }

    cout << "      +" << border << "+\n";
    cout << "  Map Key : (P) You  |  S Start  |  E Goal  |  0 Open Path  |  . Visited  | [1] Wall\n";
    cout << "  Controls: [W] Up   | [A] Left  | [S] Down | [D] Right\n";
}

// Checks each move against walls and borders, updates player state and redraws the maze
bool validatePath(const char maze[MAX_SIZE][MAX_SIZE], int rows, int cols,
    const string& sequence, PlayerState& player) {
    for (size_t i = 0; i < sequence.size(); i++) {
        char move = sequence[i];
        int nextRow = player.row;
        int nextCol = player.col;

        if (move == 'W') {
            nextRow--;
        }
        else if (move == 'A') {
            nextCol--;
        }
        else if (move == 'S') {
            nextRow++;
        }
        else if (move == 'D') {
            nextCol++;
        }

        if (nextRow < 0 || nextRow >= rows || nextCol < 0 || nextCol >= cols) {
            cout << "\n  [Blocked on step " << (i + 1) << "] Going " << moveName(move)
                << " (" << move << ") goes outside the maze edge!\n"
                << "  You stayed safely at Row " << player.row
                << ", Col " << player.col << ".\n";
            return false;
        }

        if (maze[nextRow][nextCol] == '1') {
            cout << "\n  [Blocked on step " << (i + 1) << "] Going " << moveName(move)
                << " (" << move << ") hits a Wall [1] at Row " << nextRow
                << ", Col " << nextCol << "!\n"
                << "  You stayed safely at Row " << player.row
                << ", Col " << player.col << ".\n";
            return false;
        }

        player.row = nextRow;
        player.col = nextCol;
        player.moveCount++;
        player.history += move;
        player.visited[player.row][player.col] = true;

        cout << "\n  Move #" << player.moveCount << ": Went " << moveName(move)
            << " (" << move << ") -> Now at Row " << player.row
            << ", Col " << player.col;
        displayMaze(maze, rows, cols, player);

        if (maze[player.row][player.col] == 'E') {
            player.reachedEnd = true;
            if (i + 1 < sequence.size()) {
                cout << "  (You reached Goal E early, so extra moves at the end were skipped.)\n";
            }
            return true;
        }
    }

    return player.reachedEnd;
}

// Displays coordinates, current tile type, move count and open next steps
void showCurrentPosition(const char maze[MAX_SIZE][MAX_SIZE], int rows, int cols,
    const PlayerState& player) {
    char tile = maze[player.row][player.col];
    string place = (tile == 'S') ? "Start Point (S)"
        : (tile == 'E') ? "Goal / End Point (E)"
        : "Open Path (0)";

    cout << "\n  ========= YOUR CURRENT POSITION =========\n"
        << "  Location       : Row " << player.row << ", Col " << player.col << "\n"
        << "  Standing On    : " << place << "\n"
        << "  Moves Taken    : " << player.moveCount << "\n"
        << "  Open Next Step : "
        << getOpenDirections(maze, rows, cols, player.row, player.col) << "\n";

    displayMaze(maze, rows, cols, player);
}

// Prints total valid moves, pressed keys, full directions and completion status
void showPathHistory(const PlayerState& player) {
    cout << "\n  ============= PATH HISTORY ==============\n"
        << "  Total Valid Moves : " << player.moveCount << "\n";

    if (player.history.empty()) {
        cout << "  Moves Made        : None yet (still at Start S).\n";
    }
    else {
        cout << "  Keys Pressed      : ";
        for (size_t i = 0; i < player.history.size(); i++) {
            cout << player.history[i];
            if (i + 1 < player.history.size()) {
                cout << " -> ";
            }
        }
        cout << "\n  Directions Taken  : ";
        for (size_t i = 0; i < player.history.size(); i++) {
            cout << moveName(player.history[i]);
            if (i + 1 < player.history.size()) {
                cout << ", ";
            }
        }
        cout << "\n";
    }

    cout << "  Progress          : "
        << (player.reachedEnd ? "Goal (E) Reached!" : "Still searching for Goal (E)")
        << "\n  =========================================\n";
}

// Prints the six-option main menu for the switch loop
void printMenu(int rows, int cols) {
    cout << "\n  ================ MAIN MENU ================\n"
        << "  1. Generate new maze       (New " << rows << "x" << cols << " map)\n"
        << "  2. Change maze size        (Pick new rows & columns)\n"
        << "  3. Input and validate path (Move using W, A, S, D)\n"
        << "  4. Show current position   (Where am I right now?)\n"
        << "  5. Show path history       (List all my valid moves)\n"
        << "  6. Quit                    (Exit game)\n"
        << "  ===========================================\n";
}

// Initializes the maze and runs the switch-driven main menu loop
int main() {
    mt19937 rng(random_device{}());

    char maze[MAX_SIZE][MAX_SIZE]{};
    PlayerState player;

    cout << "\n  ====================================================\n"
        << "              WELCOME TO MAZE PATH VALIDATOR          \n"
        << "  ====================================================\n"
        << "  HOW TO PLAY:\n"
        << "  - Start at 'S' (top-left) and reach 'E' (bottom-right).\n"
        << "  - Walk on Open Paths (0) and avoid Walls [1].\n"
        << "  - Move with W (Up), A (Left), S (Down), D (Right).\n"
        << "  - You can enter 1 move (like D) or a full chain (like SSDDW).\n"
        << "  ====================================================\n\n";

    int rows = readValidatedInt("  Choose maze height / rows (2 to 20): ", MIN_SIZE, MAX_SIZE);
    int cols = readValidatedInt("  Choose maze width / columns (2 to 20): ", MIN_SIZE, MAX_SIZE);

    generateMaze(maze, rows, cols, player, rng);
    cout << "\n  New " << rows << "x" << cols << " maze is ready!";
    displayMaze(maze, rows, cols, player);

    bool running = true;
    while (running) {
        printMenu(rows, cols);
        int choice = readValidatedInt("  Enter menu number (1-6): ", 1, 6);

        switch (choice) {
        case 1: {
            generateMaze(maze, rows, cols, player, rng);
            cout << "\n  Generated a fresh " << rows << "x" << cols << " maze!";
            displayMaze(maze, rows, cols, player);
            break;
        }
        case 2: {
            cout << "\n  --- Change Maze Dimensions ---\n";
            rows = readValidatedInt("  New height / rows (2 to 20): ", MIN_SIZE, MAX_SIZE);
            cols = readValidatedInt("  New width / columns (2 to 20): ", MIN_SIZE, MAX_SIZE);
            generateMaze(maze, rows, cols, player, rng);
            cout << "\n  Maze updated to " << rows << "x" << cols << "!";
            displayMaze(maze, rows, cols, player);
            break;
        }
        case 3: {
            cout << "\n  --- Enter Your Path ---\n";
            if (player.reachedEnd) {
                cout << "  You already reached Goal (E) in " << player.moveCount << " move(s).\n"
                    << "    1 = Replay this same maze from Start (S)\n"
                    << "    2 = Generate a new " << rows << "x" << cols << " maze\n"
                    << "    3 = Back to Main Menu\n";
                int postWin = readValidatedInt("  Choose 1, 2, or 3: ", 1, 3);

                if (postWin == 1) {
                    player.reset();
                    cout << "\n  Restarted from Start (S)!";
                    displayMaze(maze, rows, cols, player);
                }
                else if (postWin == 2) {
                    generateMaze(maze, rows, cols, player, rng);
                    cout << "\n  Generated a fresh " << rows << "x" << cols << " maze!";
                    displayMaze(maze, rows, cols, player);
                    break;
                }
                else {
                    break;
                }
            }
            else if (player.moveCount > 0) {
                cout << "  You already made " << player.moveCount
                    << " move(s) and are at Row " << player.row
                    << ", Col " << player.col << ".\n"
                    << "    1 = Continue walking from here\n"
                    << "    2 = Restart from Start (S) at Row 0, Col 0\n";
                int mode = readValidatedInt("  Choose 1 or 2: ", 1, 2);

                if (mode == 2) {
                    player.reset();
                    cout << "\n  Moved back to Start (S)!";
                    displayMaze(maze, rows, cols, player);
                }
            }

            cout << "  Open directions from Row " << player.row << ", Col " << player.col
                << ": " << getOpenDirections(maze, rows, cols, player.row, player.col) << "\n";

            string moves = readValidatedMoves();
            if (validatePath(maze, rows, cols, moves, player)) {
                cout << "\n  **************************************************\n"
                    << "   VICTORY! You reached Goal (E) without hitting walls!\n"
                    << "   Total Moves: " << player.moveCount
                    << "  |  Path: " << player.history << "\n"
                    << "  **************************************************\n";
            }
            else {
                cout << "\n  Goal (E) not reached yet. Valid moves made so far: "
                    << player.moveCount << ".\n"
                    << "  Tip: Pick option 3 again to keep going or try a new route!\n";
            }
            break;
        }
        case 4: {
            showCurrentPosition(maze, rows, cols, player);
            break;
        }
        case 5: {
            showPathHistory(player);
            break;
        }
        case 6: {
            cout << "\n  Thanks for playing Maze Path Validator. Goodbye!\n";
            running = false;
            break;
        }
        default: {
            break;
        }
        }
    }

    return 0;
}
