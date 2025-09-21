#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <thread>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>

using namespace std;

const int BOARD_WIDTH = 20;
const int BOARD_HEIGHT = 15;

// ANSI Color codes for Linux Terminal
const string RESET = "\033[0m";
const string WHITE = "\033[37m";
const string BRIGHT_GREEN = "\033[92m";
const string BRIGHT_RED = "\033[91m";
const string BRIGHT_YELLOW = "\033[93m";

// Direction enumeration
enum Direction {
    UP = 0,
    DOWN = 1,
    LEFT = 2,
    RIGHT = 3
};

// Position structure
struct Position {
    int x, y;
    Position(int x = 0, int y = 0) : x(x), y(y) {}
    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
};

class Snake {
private:
    vector<vector<int>> board;
    vector<Position> snake;
    Position food;
    Direction currentDirection;
    int score;
    bool gameOver;
    bool gameStarted;
    struct termios oldTermios;

    // Terminal setup functions
    void setupTerminal() {
        struct termios newTermios;
        tcgetattr(STDIN_FILENO, &oldTermios);
        newTermios = oldTermios;
        newTermios.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newTermios);
        fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);
    }

    void restoreTerminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldTermios);
    }

    void clearScreen() {
        cout << "\033[2J\033[H";
    }

    void gotoxy(int x, int y) {
        cout << "\033[" << y + 1 << ";" << x + 1 << "H";
    }

    void hideCursor() {
        cout << "\033[?25l";
    }

    void showCursor() {
        cout << "\033[?25h";
    }

    int kbhit() {
        fd_set readfds;
        struct timeval timeout;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
        return select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout) > 0;
    }

    char getch() {
        return getchar();
    }

    // Initialize snake with starting size of 5 segments
    void initializeSnake() {
        snake.clear();
        int startX = BOARD_WIDTH / 2;
        int startY = BOARD_HEIGHT / 2;
        
        // Create snake with 5 initial segments
        for (int i = 0; i < 5; i++) {
            snake.push_back(Position(startX - i, startY));
        }
        
        currentDirection = RIGHT;
    }

    // Generate random food position
    void generateFood() {
        do {
            food.x = rand() % BOARD_WIDTH;
            food.y = rand() % BOARD_HEIGHT;
        } while (isSnakePosition(food));
    }

    // Check if position is occupied by snake
    bool isSnakePosition(const Position& pos) {
        for (const auto& segment : snake) {
            if (segment == pos) {
                return true;
            }
        }
        return false;
    }

    // Update board representation
    void updateBoard() {
        // Clear board
        for (int y = 0; y < BOARD_HEIGHT; y++) {
            for (int x = 0; x < BOARD_WIDTH; x++) {
                board[y][x] = 0;
            }
        }

        // Place snake (1 = snake body, 2 = snake head)
        for (size_t i = 0; i < snake.size(); i++) {
            if (i == 0) {
                board[snake[i].y][snake[i].x] = 2; // Head
            } else {
                board[snake[i].y][snake[i].x] = 1; // Body
            }
        }

        // Place food (3 = food)
        board[food.y][food.x] = 3;
    }

    // Draw the game board with frame
    void drawBoard() {
        updateBoard();

        // Draw top frame
        gotoxy(1, 2);
        cout << WHITE << "╔";
        for (int i = 0; i < BOARD_WIDTH * 2; i++) cout << "═";
        cout << "╗" << RESET;

        // Draw sides and content
        for (int y = 0; y < BOARD_HEIGHT; y++) {
            // Left frame
            gotoxy(1, y + 3);
            cout << WHITE << "║" << RESET;

            // Board content
            for (int x = 0; x < BOARD_WIDTH; x++) {
                gotoxy(x * 2 + 2, y + 3);
                switch (board[y][x]) {
                    case 0: // Empty space - show grid
                        cout << WHITE << "·" << RESET << " ";
                        break;
                    case 1: // Snake body
                    case 2: // Snake head
                        cout << BRIGHT_GREEN << "██" << RESET;
                        break;
                    case 3: // Food
                        cout << BRIGHT_RED << "●●" << RESET;
                        break;
                }
            }

            // Right frame
            gotoxy(BOARD_WIDTH * 2 + 2, y + 3);
            cout << WHITE << "║" << RESET;
        }

        // Draw bottom frame
        gotoxy(1, BOARD_HEIGHT + 3);
        cout << WHITE << "╚";
        for (int i = 0; i < BOARD_WIDTH * 2; i++) cout << "═";
        cout << "╝" << RESET;
    }

    // Draw UI elements
    void drawUI() {
        // Score display
        gotoxy(1, 1);
        cout << WHITE << "Score: " << BRIGHT_YELLOW << score << RESET;

        // Length display
        gotoxy(20, 1);
        cout << WHITE << "Length: " << BRIGHT_YELLOW << snake.size() << RESET;
    }

    // Show start screen
    void showStartScreen() {
        clearScreen();
        
        gotoxy(15, 5);
        cout << BRIGHT_GREEN << "=== SNAKE GAME ===" << RESET;
        
        gotoxy(12, 8);
        cout << WHITE << "Controls:" << RESET;
        gotoxy(12, 9);
        cout << "W - Move Up";
        gotoxy(12, 10);
        cout << "S - Move Down";
        gotoxy(12, 11);
        cout << "A - Move Left";
        gotoxy(12, 12);
        cout << "D - Move Right";
        
        gotoxy(10, 15);
        cout << WHITE << "Press any key to start..." << RESET;
        
        cout.flush();
        
        // Wait for any key press
        fcntl(STDIN_FILENO, F_SETFL, 0); // Blocking mode
        getchar();
        fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK); // Non-blocking mode
    }

    // Show game over screen
    void showGameOverScreen() {
        clearScreen();
        
        gotoxy(15, 8);
        cout << BRIGHT_RED << "GAME OVER!" << RESET;
        
        gotoxy(12, 10);
        cout << WHITE << "Final Score: " << BRIGHT_YELLOW << score << RESET;
        
        gotoxy(12, 11);
        cout << WHITE << "Snake Length: " << BRIGHT_YELLOW << snake.size() << RESET;
        
        gotoxy(10, 14);
        cout << WHITE << "Press any key to exit." << RESET;
        
        cout.flush();
        
        // Wait for any key press
        fcntl(STDIN_FILENO, F_SETFL, 0); // Blocking mode
        getchar();
    }

    // Handle user input
    void handleInput() {
        if (kbhit()) {
            char key = getch();
            switch (key) {
                case 'w':
                case 'W':
                    if (currentDirection != DOWN) {
                        currentDirection = UP;
                    }
                    break;
                case 's':
                case 'S':
                    if (currentDirection != UP) {
                        currentDirection = DOWN;
                    }
                    break;
                case 'a':
                case 'A':
                    if (currentDirection != RIGHT) {
                        currentDirection = LEFT;
                    }
                    break;
                case 'd':
                case 'D':
                    if (currentDirection != LEFT) {
                        currentDirection = RIGHT;
                    }
                    break;
                case 'q':
                case 'Q':
                    gameOver = true;
                    break;
            }
        }
    }

    // Move snake based on current direction
    void moveSnake() {
        Position newHead = snake[0];
        
        // Calculate new head position
        switch (currentDirection) {
            case UP:
                newHead.y--;
                break;
            case DOWN:
                newHead.y++;
                break;
            case LEFT:
                newHead.x--;
                break;
            case RIGHT:
                newHead.x++;
                break;
        }

        // Check wall collision
        if (newHead.x < 0 || newHead.x >= BOARD_WIDTH || 
            newHead.y < 0 || newHead.y >= BOARD_HEIGHT) {
            gameOver = true;
            return;
        }

        // Check self collision
        for (const auto& segment : snake) {
            if (newHead == segment) {
                gameOver = true;
                return;
            }
        }

        // Add new head
        snake.insert(snake.begin(), newHead);

        // Check if food was eaten
        if (newHead == food) {
            score += 10;
            generateFood();
        } else {
            // Remove tail if no food eaten
            snake.pop_back();
        }
    }

    // Check if snake should move (game speed control)
    bool shouldMove() {
        static auto lastMove = chrono::steady_clock::now();
        auto now = chrono::steady_clock::now();
        
        // Game speed: 200ms between moves (adjustable)
        int moveDelay = 200;
        
        if (chrono::duration_cast<chrono::milliseconds>(now - lastMove).count() >= moveDelay) {
            lastMove = now;
            return true;
        }
        return false;
    }

public:
    Snake() : board(BOARD_HEIGHT, vector<int>(BOARD_WIDTH, 0)),
              score(0), gameOver(false), gameStarted(false) {
        srand(time(nullptr));
        setupTerminal();
        hideCursor();
    }

    ~Snake() {
        showCursor();
        restoreTerminal();
    }

    // Main game loop
    void run() {
        // Show start screen
        showStartScreen();
        
        // Initialize game
        initializeSnake();
        generateFood();
        gameStarted = true;

        // Main game loop
        while (!gameOver) {
            clearScreen();
            drawUI();
            drawBoard();
            handleInput();

            if (shouldMove()) {
                moveSnake();
            }

            cout.flush();
            this_thread::sleep_for(chrono::milliseconds(16)); // ~60 FPS
        }

        // Show game over screen
        showGameOverScreen();
    }
};

int main() {
    Snake game;
    game.run();
    return 0;
}
