#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
    static void sleep_ms(int ms) { Sleep(ms); }
#else
    #include <unistd.h>
    #include <termios.h>
    #include <fcntl.h>

    static struct termios orig_term;
    static bool term_raw = false;

    static void restore_terminal(void) {
        if (term_raw) {
            tcsetattr(STDIN_FILENO, TCSANOW, &orig_term);
            term_raw = false;
        }
        printf("\x1b[?25h\x1b[0m\n");
        fflush(stdout);
    }

    static void enable_raw_mode(void) {
        if (tcgetattr(STDIN_FILENO, &orig_term) == 0) {
            struct termios raw = orig_term;
            raw.c_lflag &= ~(ICANON | ECHO);
            tcsetattr(STDIN_FILENO, TCSANOW, &raw);
            term_raw = true;
            atexit(restore_terminal);
        }
    }

    static int kbhit_posix(void) {
        struct termios oldt, newt;
        int ch;
        int oldf;

        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
        oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

        ch = getchar();

        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        fcntl(STDIN_FILENO, F_SETFL, oldf);

        if (ch != EOF) {
            ungetc(ch, stdin);
            return 1;
        }
        return 0;
    }

    static int getch_posix(void) {
        return getchar();
    }

    static void sleep_ms(int ms) {
        usleep((useconds_t)ms * 1000);
    }
#endif

#define WIDTH 42
#define HEIGHT 20
#define BIRD_X 10
#define NUM_PIPES 3
#define PIPE_GAP 6
#define PIPE_SPACING 18

typedef struct {
    int x;
    int gap_y;
    bool scored;
} Pipe;

static int rand_range(int min_val, int max_val) {
    return min_val + rand() % (max_val - min_val + 1);
}

static void reset_pipe(Pipe *p, int start_x) {
    p->x = start_x;
    p->gap_y = rand_range(3, HEIGHT - PIPE_GAP - 3);
    p->scored = false;
}

static void init_game(float *bird_y, float *vy, int *score, bool *game_over, Pipe pipes[NUM_PIPES]) {
    *bird_y = (float)(HEIGHT / 2);
    *vy = 0.0f;
    *score = 0;
    *game_over = false;

    for (int i = 0; i < NUM_PIPES; i++) {
        reset_pipe(&pipes[i], WIDTH + i * PIPE_SPACING);
    }
}

static void render(float bird_y, int score, bool game_over, const Pipe pipes[NUM_PIPES]) {
    int by = (int)(bird_y + 0.5f);
    printf("\x1b[H"); // Move cursor to top-left to reduce flicker

    printf("\x1b[1;33mFLAPPY BIRD (C)\x1b[0m   Score: \x1b[1;32m%d\x1b[0m   [SPACE/W: Flap | R: Restart | Q: Quit]\n", score);

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (y == 0 || y == HEIGHT - 1) {
                putchar('=');
                continue;
            }

            if (x == BIRD_X && y == by) {
                printf("\x1b[1;36m@\x1b[0m");
                continue;
            }

            bool printed_pipe = false;
            for (int i = 0; i < NUM_PIPES; i++) {
                if (x == pipes[i].x || x == pipes[i].x + 1) {
                    if (y < pipes[i].gap_y || y >= pipes[i].gap_y + PIPE_GAP) {
                        printf("\x1b[1;32m#\x1b[0m");
                        printed_pipe = true;
                        break;
                    }
                }
            }

            if (!printed_pipe) {
                putchar(' ');
            }
        }
        putchar('\n');
    }

    if (game_over) {
        printf("\n\x1b[1;31mGAME OVER!\x1b[0m Final Score: \x1b[1;33m%d\x1b[0m — Press \x1b[1mR\x1b[0m to play again or \x1b[1mQ\x1b[0m to quit.\n", score);
    } else {
        printf("\n\x1b[90mFly through the gaps (#) without hitting pipes, ceiling, or floor.\x1b[0m\n");
    }

    fflush(stdout);
}

int main(void) {
    srand((unsigned int)time(NULL));

#ifndef _WIN32
    enable_raw_mode();
#endif

    printf("\x1b[?25l\x1b[2J"); // Hide cursor and clear screen once
    fflush(stdout);

    float bird_y = 0.0f;
    float vy = 0.0f;
    int score = 0;
    bool game_over = false;
    Pipe pipes[NUM_PIPES];

    init_game(&bird_y, &vy, &score, &game_over, pipes);

    const float gravity = 0.22f;
    const float flap_velocity = -1.35f;
    int tick = 0;

    while (true) {
        int has_key = 0;
#ifdef _WIN32
        has_key = _kbhit();
#else
        has_key = kbhit_posix();
#endif

        while (has_key) {
#ifdef _WIN32
            int ch = _getch();
            has_key = _kbhit();
#else
            int ch = getch_posix();
            has_key = kbhit_posix();
#endif
            if (ch == 'q' || ch == 'Q') {
                printf("\x1b[?25h\x1b[0m\n");
                return 0;
            } else if ((ch == 'r' || ch == 'R') && game_over) {
                init_game(&bird_y, &vy, &score, &game_over, pipes);
                tick = 0;
            } else if ((ch == ' ' || ch == 'w' || ch == 'W') && !game_over) {
                vy = flap_velocity;
            }
        }

        if (!game_over) {
            vy += gravity;
            bird_y += vy;

            if (bird_y < 1.0f) {
                bird_y = 1.0f;
                vy = 0.0f;
            }

            if (bird_y >= (float)(HEIGHT - 1)) {
                bird_y = (float)(HEIGHT - 1);
                game_over = true;
            }

            // Move pipes every 2 ticks for balanced speed
            if (tick % 2 == 0) {
                for (int i = 0; i < NUM_PIPES; i++) {
                    pipes[i].x -= 1;

                    if (!pipes[i].scored && pipes[i].x + 1 < BIRD_X) {
                        pipes[i].scored = true;
                        score++;
                    }

                    if (pipes[i].x < -1) {
                        int max_x = pipes[0].x;
                        for (int j = 1; j < NUM_PIPES; j++) {
                            if (pipes[j].x > max_x) {
                                max_x = pipes[j].x;
                            }
                        }
                        int next_x = (max_x < WIDTH) ? WIDTH + PIPE_SPACING : max_x + PIPE_SPACING;
                        reset_pipe(&pipes[i], next_x);
                    }
                }
            }

            // Collision check with pipes
            int by = (int)(bird_y + 0.5f);
            for (int i = 0; i < NUM_PIPES; i++) {
                if (BIRD_X == pipes[i].x || BIRD_X == pipes[i].x + 1) {
                    if (by < pipes[i].gap_y || by >= pipes[i].gap_y + PIPE_GAP) {
                        game_over = true;
                        break;
                    }
                }
            }

            tick++;
        }

        render(bird_y, score, game_over, pipes);
        sleep_ms(65);
    }
}