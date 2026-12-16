import atexit
import os
import random
import sys
import time

WIDTH = 42
HEIGHT = 20
BIRD_X = 10
NUM_PIPES = 3
PIPE_GAP = 6
PIPE_SPACING = 18
GRAVITY = 0.22
FLAP_VELOCITY = -1.35
TICK_SLEEP = 0.065


class KeyReader:
    def __init__(self):
        self.is_windows = os.name == "nt"
        self.fd = None
        self.old_settings = None

        if not self.is_windows and sys.stdin.isatty():
            import termios
            import tty

            self.fd = sys.stdin.fileno()
            self.old_settings = termios.tcgetattr(self.fd)
            tty.setcbreak(self.fd)
            atexit.register(self.restore)

    def restore(self):
        if not self.is_windows and self.fd is not None and self.old_settings is not None:
            import termios

            try:
                termios.tcsetattr(self.fd, termios.TCSADRAIN, self.old_settings)
            except termios.error:
                pass
            self.old_settings = None
        sys.stdout.write("\x1b[?25h\x1b[0m\n")
        sys.stdout.flush()

    def poll_keys(self):
        keys = []
        if self.is_windows:
            import msvcrt

            while msvcrt.kbhit():
                ch = msvcrt.getwch()
                if ch in ("\x00", "\xe0"):
                    if msvcrt.kbhit():
                        msvcrt.getwch()
                else:
                    keys.append(ch)
        else:
            import select

            if self.fd is None:
                return keys
            while True:
                ready, _, _ = select.select([self.fd], [], [], 0.0)
                if not ready:
                    break
                ch = os.read(self.fd, 1).decode("utf-8", errors="ignore")
                if ch:
                    keys.append(ch)
        return keys


def make_pipe(start_x):
    return {
        "x": start_x,
        "gap_y": random.randint(3, HEIGHT - PIPE_GAP - 3),
        "scored": False,
    }


def init_game():
    pipes = [make_pipe(WIDTH + i * PIPE_SPACING) for i in range(NUM_PIPES)]
    return {
        "bird_y": float(HEIGHT // 2),
        "vy": 0.0,
        "score": 0,
        "game_over": False,
        "pipes": pipes,
        "tick": 0,
    }


def render(state):
    by = int(state["bird_y"] + 0.5)
    pipes = state["pipes"]
    score = state["score"]
    game_over = state["game_over"]

    lines = [
        "\x1b[H",
        f"\x1b[1;33mFLAPPY BIRD (PYTHON)\x1b[0m   Score: \x1b[1;32m{score}\x1b[0m   [SPACE/W: Flap | R: Restart | Q: Quit]\n",
    ]

    for y in range(HEIGHT):
        row = []
        for x in range(WIDTH):
            if y == 0 or y == HEIGHT - 1:
                row.append("=")
            elif x == BIRD_X and y == by:
                row.append("\x1b[1;36m@\x1b[0m")
            else:
                printed_pipe = False
                for p in pipes:
                    if x in (p["x"], p["x"] + 1):
                        if y < p["gap_y"] or y >= p["gap_y"] + PIPE_GAP:
                            row.append("\x1b[1;32m#\x1b[0m")
                            printed_pipe = True
                            break
                if not printed_pipe:
                    row.append(" ")
        lines.append("".join(row) + "\n")

    if game_over:
        lines.append(
            f"\n\x1b[1;31mGAME OVER!\x1b[0m Final Score: \x1b[1;33m{score}\x1b[0m — Press \x1b[1mR\x1b[0m to play again or \x1b[1mQ\x1b[0m to quit.\n"
        )
    else:
        lines.append("\n\x1b[90mFly through the gaps (#) without hitting pipes, ceiling, or floor.\x1b[0m\n")

    sys.stdout.write("".join(lines))
    sys.stdout.flush()


def main():
    reader = KeyReader()
    sys.stdout.write("\x1b[?25l\x1b[2J")
    sys.stdout.flush()

    state = init_game()

    try:
        while True:
            for ch in reader.poll_keys():
                if ch in ("q", "Q"):
                    return
                if ch in ("r", "R") and state["game_over"]:
                    state = init_game()
                elif ch in (" ", "w", "W") and not state["game_over"]:
                    state["vy"] = FLAP_VELOCITY

            if not state["game_over"]:
                state["vy"] += GRAVITY
                state["bird_y"] += state["vy"]

                if state["bird_y"] < 1.0:
                    state["bird_y"] = 1.0
                    state["vy"] = 0.0

                if state["bird_y"] >= float(HEIGHT - 1):
                    state["bird_y"] = float(HEIGHT - 1)
                    state["game_over"] = True

                if state["tick"] % 2 == 0:
                    for p in state["pipes"]:
                        p["x"] -= 1

                        if not p["scored"] and p["x"] + 1 < BIRD_X:
                            p["scored"] = True
                            state["score"] += 1

                        if p["x"] < -1:
                            max_x = max(pipe["x"] for pipe in state["pipes"])
                            next_x = (WIDTH + PIPE_SPACING) if max_x < WIDTH else (max_x + PIPE_SPACING)
                            new_p = make_pipe(next_x)
                            p["x"] = new_p["x"]
                            p["gap_y"] = new_p["gap_y"]
                            p["scored"] = new_p["scored"]

                by = int(state["bird_y"] + 0.5)
                for p in state["pipes"]:
                    if BIRD_X in (p["x"], p["x"] + 1):
                        if by < p["gap_y"] or by >= p["gap_y"] + PIPE_GAP:
                            state["game_over"] = True
                            break

                state["tick"] += 1

            render(state)
            time.sleep(TICK_SLEEP)
    finally:
        reader.restore()


if __name__ == "__main__":
    main()