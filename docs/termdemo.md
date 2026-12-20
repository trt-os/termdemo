covers: `src/termdemo.c`

# termdemo
A command line program that demonstrates a terminal, written against POSIX only: `tcgetattr`/`tcsetattr`/`cfmakeraw`/`isatty`/`tcgetwinsize` from the SDK's `trtos_term.h`, `read`, `write` and escape sequences. It needs its stdin to be a terminal (`isatty`), else it prints a message on stderr and exits 1. The system starts it in `trt-term`; it is installed as `/bin/termdemo`.

## What it shows, in order
1. Text styles: bold, underline, reverse and combinations (SGR 1, 4, 7).
2. 16 colours (SGR 30-37, 90-97 foreground; 40-47, 100-107 background).
3. 256 colours (SGR 38;5 / 48;5: the 6x6x6 cube and the grey ramp) and 24-bit colour (48;2).
4. Cursor addressing: relative moves (CUU, CUD, CUF, CUB) and save/restore (ESC [ s, ESC [ u), used to draw a box (at column 57) beside a line of text that is shorter than that.
5. Queries: window size (ioctl `TIOCGWINSZ` through `tcgetwinsize`) and the cursor position report (ESC [ 6 n, answer ESC [ row ; col R, read in raw mode with VMIN 0 and VTIME 5, so a terminal that never answers costs half a second).
6. Line mode: asks a name with the tty in its default canonical mode, so the kernel does the editing and echo.
7. Raw mode (`cfmakeraw`): each key press is printed as a name and its bytes (arrows arrive as ESC [ A..D, Home/End as ESC [ H/F, Delete as ESC [ 3 ~); `q` quits. The cursor is hidden meanwhile (ESC [ ? 25 l).
The saved termios is always restored before the program exits.

## Output
Written with CR LF, so it looks right with or without output processing. ASCII only (the system font has nothing else).

## Tests
`trtos-image`'s `test_term.mjs` runs it on a pty and checks the escape sequences it writes and how it answers keys, and `trt-term`'s tests show them rendered.
