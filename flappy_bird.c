#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <conio.h>
#include <windows.h>

#define WIDTH 80
#define HEIGHT 24
#define BIRD_X 18
#define PIPE_COUNT 3
#define PIPE_WIDTH 5
#define PIPE_GAP 8

typedef struct {
    int x;
    int gapY;
    int scored;
} Pipe;

static HANDLE console;
static Pipe pipes[PIPE_COUNT];

static void hideCursor(void) {
    CONSOLE_CURSOR_INFO cursor;
    cursor.dwSize = 1;
    cursor.bVisible = FALSE;
    SetConsoleCursorInfo(console, &cursor);
}

static void setCursor(int x, int y) {
    COORD position = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(console, position);
}

static void clearScreen(void) {
    setCursor(0, 0);
    DWORD written;
    FillConsoleOutputCharacterA(console, ' ', WIDTH * HEIGHT, (COORD){0, 0}, &written);
    FillConsoleOutputAttribute(console, 7, WIDTH * HEIGHT, (COORD){0, 0}, &written);
}

static int randomGap(void) {
    return 4 + rand() % (HEIGHT - PIPE_GAP - 8);
}

static void resetGame(Pipe *pipeList) {
    for (int i = 0; i < PIPE_COUNT; i++) {
        pipeList[i].x = WIDTH + i * 27;
        pipeList[i].gapY = randomGap();
        pipeList[i].scored = 0;
    }
}

static void drawPipe(const Pipe *pipe) {
    for (int y = 1; y < HEIGHT - 1; y++) {
        if (y >= pipe->gapY && y < pipe->gapY + PIPE_GAP) {
            continue;
        }

        for (int x = pipe->x; x < pipe->x + PIPE_WIDTH; x++) {
            if (x >= 0 && x < WIDTH) {
                setCursor(x, y);
                putchar('#');
            }
        }
    }
}

static void draw(int birdY, int score) {
    clearScreen();

    setCursor(2, 0);
    printf("FLAPPY BIRD   Score: %d", score);
    setCursor(0, HEIGHT - 1);
    printf("Press SPACE to flap, Q to quit");

    for (int i = 0; i < PIPE_COUNT; i++) {
        drawPipe(&pipes[i]);
    }

    if (birdY >= 1 && birdY < HEIGHT - 1) {
        setCursor(BIRD_X, birdY);
        putchar('O');
        setCursor(BIRD_X + 1, birdY);
        putchar('>');
    }

    fflush(stdout);
}

static int hasCollision(int birdY) {
    if (birdY <= 0 || birdY >= HEIGHT - 1) {
        return 1;
    }

    for (int i = 0; i < PIPE_COUNT; i++) {
        if (BIRD_X + 1 >= pipes[i].x && BIRD_X <= pipes[i].x + PIPE_WIDTH - 1) {
            if (birdY < pipes[i].gapY || birdY >= pipes[i].gapY + PIPE_GAP) {
                return 1;
            }
        }
    }

    return 0;
}

static void gameOver(int score) {
    setCursor(WIDTH / 2 - 7, HEIGHT / 2);
    printf("GAME OVER!");
    setCursor(WIDTH / 2 - 10, HEIGHT / 2 + 1);
    printf("Final score: %d", score);
    setCursor(WIDTH / 2 - 14, HEIGHT / 2 + 3);
    printf("Press any key to exit...");
    fflush(stdout);
    _getch();
}

int main(void) {
    srand((unsigned int)time(NULL));
    console = GetStdHandle(STD_OUTPUT_HANDLE);
    hideCursor();

    int birdY = HEIGHT / 2;
    int velocity = 0;
    int score = 0;
    resetGame(pipes);

    for (;;) {
        if (_kbhit()) {
            int key = _getch();
            if (key == ' ' || key == 72) {
                velocity = -3;
            } else if (key == 'q' || key == 'Q') {
                return 0;
            }
        }

        velocity++;
        if (velocity > 4) {
            velocity = 4;
        }
        birdY += velocity;

        for (int i = 0; i < PIPE_COUNT; i++) {
            pipes[i].x--;

            if (pipes[i].x + PIPE_WIDTH < 0) {
                int farthest = 0;
                for (int j = 0; j < PIPE_COUNT; j++) {
                    if (pipes[j].x > farthest) {
                        farthest = pipes[j].x;
                    }
                }
                pipes[i].x = farthest + 27;
                pipes[i].gapY = randomGap();
                pipes[i].scored = 0;
            }

            if (!pipes[i].scored && pipes[i].x + PIPE_WIDTH < BIRD_X) {
                pipes[i].scored = 1;
                score++;
            }
        }

        draw(birdY, score);

        if (hasCollision(birdY)) {
            gameOver(score);
            break;
        }

        Sleep(70);
    }

    setCursor(0, HEIGHT);
    return 0;
}
