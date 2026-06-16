#include <iostream>
#include <thread>
#include <chrono>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>

// Simple game constants
const int WIDTH = 40;
const int HEIGHT = 20;

// Game state
int ballX = WIDTH / 2, ballY = HEIGHT / 2;
int ballDirX = 1, ballDirY = 1;
int playerY = HEIGHT / 2;
int aiY = HEIGHT / 2;
int playerScore = 0, aiScore = 0;

const int PADDLE_SIZE = 2; // Extends 2 in both directions (total size 5)

// Terminal control for non-blocking input
void setRawMode(bool enable) {
    static struct termios oldt, newt;
    if (enable) {
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    } else {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    }
}

bool kbhit() {
    struct timeval tv = { 0L, 0L };
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

void draw() {
    // Move cursor to top-left to avoid flickering
    std::cout << "\033[H";
    for (int i = 0; i < WIDTH + 2; i++) std::cout << "#";
    std::cout << std::endl;
    for (int i = 0; i < HEIGHT; i++) {
        std::cout << "#";
        for (int j = 0; j < WIDTH; j++) {
            if (i == ballY && j == ballX) std::cout << "O";
            else if (j == 0 && i >= playerY - PADDLE_SIZE && i <= playerY + PADDLE_SIZE) std::cout << "|";
            else if (j == WIDTH - 1 && i >= aiY - PADDLE_SIZE && i <= aiY + PADDLE_SIZE) std::cout << "|";
            else std::cout << " ";
        }
        std::cout << "#" << std::endl;
    }
    for (int i = 0; i < WIDTH + 2; i++) std::cout << "#";
    std::cout << std::endl << "Score: " << playerScore << " - " << aiScore << " (Press 'q' to quit)" << std::endl;
}

void update() {
    ballX += ballDirX;
    ballY += ballDirY;

    // Walls
    if (ballY <= 0 || ballY >= HEIGHT - 1) ballDirY *= -1;

    // Paddles
    if (ballX == 1 && ballY >= playerY - PADDLE_SIZE && ballY <= playerY + PADDLE_SIZE) ballDirX *= -1;
    if (ballX == WIDTH - 2 && ballY >= aiY - PADDLE_SIZE && ballY <= aiY + PADDLE_SIZE) ballDirX *= -1;

    // Scoring
    if (ballX < 0) { aiScore++; ballX = WIDTH / 2; ballY = HEIGHT / 2; }
    if (ballX >= WIDTH) { playerScore++; ballX = WIDTH / 2; ballY = HEIGHT / 2; }

    // AI logic (even less responsive so it's easier to defeat)
    static int aiFrameCounter = 0;
    if (aiFrameCounter++ % 2 == 0) { // Only move every other frame
        if (aiY < ballY && aiY < HEIGHT - 1 - PADDLE_SIZE) aiY++;
        else if (aiY > ballY && aiY > PADDLE_SIZE) aiY--;
    }
}

int main() {
    setRawMode(true);
    std::cout << "\033[2J"; // Clear screen

    while (true) {
        if (kbhit()) {
            char ch = getchar();
            if (ch == 'w' && playerY > PADDLE_SIZE) playerY--;
            if (ch == 's' && playerY < HEIGHT - 1 - PADDLE_SIZE) playerY++;
            if (ch == 'q') break;
        }
        update();
        draw();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    setRawMode(false);
    std::cout << "\033[2J"; // Clear screen
    std::cout << "Game Over! Final Score: " << playerScore << " - " << aiScore << std::endl;
    return 0;
}
