// termdemo: shows what a terminal can do. POSIX only: termios, read, write, ANSI escape sequences. See docs/termdemo.md.
#include "trtos_term.h"

static struct termios saved;

static void out(const char *s) {
    int n = 0;
    while (s[n]) n++;
    for (int done = 0; done < n;) {
        int w = SYS(write, 1, s + done, n - done);
        if (w <= 0) return;
        done += w;
    }
}
static void num(int v) {
    char d[12];
    int n = 0;
    if (v < 0) { out("-"); v = -v; }
    do { d[n++] = '0' + v % 10; v /= 10; } while (v);
    char s[12];
    for (int i = 0; i < n; i++) s[i] = d[n - 1 - i];
    s[n] = 0;
    out(s);
}
static void sgr(int a) { out("\x1b["); num(a); out("m"); }
static void sgr256(int fg, int color) { out(fg ? "\x1b[38;5;" : "\x1b[48;5;"); num(color); out("m"); }
static void reset(void) { out("\x1b[0m"); }
static void nl(void) { out("\r\n"); }          // CR LF, so it also works with output processing off

static void heading(const char *s) { sgr(1); sgr(36); out(s); reset(); nl(); }

static void styles(void) {
    heading("Text styles");
    sgr(1); out("bold"); reset(); out("  ");
    sgr(4); out("underline"); reset(); out("  ");
    sgr(7); out("reverse"); reset(); out("  ");
    sgr(1); sgr(4); out("bold underline"); reset(); out("  ");
    sgr(31); sgr(7); out("red reverse"); reset(); nl();
}
static void colors16(void) {
    static const char *names[8] = {"black", "red", "green", "yellow", "blue", "magenta", "cyan", "white"};
    heading("16 colours");
    for (int i = 0; i < 8; i++) { sgr(30 + i); out(names[i]); reset(); out(" "); }
    nl();
    for (int i = 0; i < 8; i++) { sgr(90 + i); out(names[i]); reset(); out(" "); }
    nl();
    for (int i = 0; i < 8; i++) { sgr(40 + i); out("   "); } reset();
    for (int i = 0; i < 8; i++) { sgr(100 + i); out("   "); } reset();
    nl();
}
static void colors256(void) {
    heading("256 colours");
    for (int row = 0; row < 3; row++) {          // the 6x6x6 cube, 72 columns a row
        for (int i = 0; i < 72; i++) { sgr256(0, 16 + row * 72 + i); out(" "); }
        reset(); nl();
    }
    for (int i = 0; i < 24; i++) { sgr256(0, 232 + i); out("   "); }
    reset(); nl();
    out("\x1b[48;2;255;128;0m  \x1b[48;2;0;128;255m  \x1b[48;2;128;255;0m  "); reset(); out(" 24-bit"); nl();
}
static void addressing(void) {
    heading("Cursor addressing");
    nl(); nl(); nl();                              // make room first, so nothing below can scroll the saved position away
    out("\x1b[3A\x1b[s");                         // up to the first of the three lines, save the cursor
    out("\x1b[40C+---------+");
    out("\x1b[1B\x1b[11D| moved   |");
    out("\x1b[1B\x1b[11D+---------+");
    out("\x1b[u");                                 // back to the saved position
    out("A box drawn beside this text by moving the cursor, then restoring it.");
    out("\x1b[3B\r");                             // down past the box
}

// Asks where the cursor is (ESC [ 6 n) and reads the answer ESC [ row ; col R. Raw mode, 0.5 s timeout.
static int cursor_position(int *row, int *col) {
    struct termios t = saved;
    cfmakeraw(&t);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 5;
    tcsetattr(0, TCSAFLUSH, &t);
    out("\x1b[6n");
    char buf[32];
    int n = 0;
    while (n < 31) {
        int r = SYS(read, 0, buf + n, 1);
        if (r <= 0) break;
        if (buf[n++] == 'R') break;
    }
    buf[n] = 0;
    tcsetattr(0, TCSAFLUSH, &saved);
    int r = 0, c = 0, i = 0;
    if (n < 6 || buf[0] != 27 || buf[1] != '[') return -1;
    for (i = 2; buf[i] >= '0' && buf[i] <= '9'; i++) r = r * 10 + buf[i] - '0';
    if (buf[i++] != ';') return -1;
    for (; buf[i] >= '0' && buf[i] <= '9'; i++) c = c * 10 + buf[i] - '0';
    if (buf[i] != 'R') return -1;
    *row = r;
    *col = c;
    return 0;
}
static void queries(void) {
    heading("Terminal queries");
    struct winsize w;
    if (tcgetwinsize(0, &w) == 0) { out("window: "); num(w.ws_col); out(" columns x "); num(w.ws_row); out(" rows"); }
    else out("window size unknown");
    nl();
    int row, col;
    if (cursor_position(&row, &col) == 0) { out("cursor reported at row "); num(row); out(", column "); num(col); }
    else out("terminal did not answer the cursor position query");
    nl();
}

// Line mode: the kernel edits the line (try Backspace, ^U, ^W) and we get it when Enter is pressed.
static void line_mode(void) {
    heading("Line mode (the tty edits the line)");
    out("Your name? ");
    char name[64];
    int n = SYS(read, 0, name, 63);
    if (n > 0 && name[n - 1] == '\n') n--;
    name[n > 0 ? n : 0] = 0;
    out("Hello, "); out(n > 0 ? name : "stranger"); out("!"); nl();
}

static const char *key_name(const char *b, int n, char *scratch) {
    static const struct { const char *seq, *name; } keys[] = {
        {"\x1b[A", "Up"}, {"\x1b[B", "Down"}, {"\x1b[C", "Right"}, {"\x1b[D", "Left"}, {"\x1b[H", "Home"}, {"\x1b[F", "End"}, {"\x1b[3~", "Delete"},
    };
    for (unsigned k = 0; k < sizeof keys / sizeof keys[0]; k++) {
        int i = 0;
        while (keys[k].seq[i] && i < n && keys[k].seq[i] == b[i]) i++;
        if (!keys[k].seq[i] && i == n) return keys[k].name;
    }
    if (n == 1 && b[0] == 27) return "Escape";
    if (n == 1 && b[0] == 13) return "Enter";
    if (n == 1 && b[0] == 9) return "Tab";
    if (n == 1 && b[0] == 127) return "Backspace";
    if (n == 1 && b[0] > 0 && b[0] < 32) { scratch[0] = 'C'; scratch[1] = 't'; scratch[2] = 'r'; scratch[3] = 'l'; scratch[4] = '-'; scratch[5] = b[0] + 64; scratch[6] = 0; return scratch; }
    return "key";
}
// Raw mode: every key arrives at once, unechoed; special keys are escape sequences. q quits.
static void raw_mode(void) {
    heading("Raw mode (press keys, q quits)");
    struct termios t = saved;
    cfmakeraw(&t);
    tcsetattr(0, TCSAFLUSH, &t);
    out("\x1b[?25l");                              // hide the cursor
    for (;;) {
        char b[16], scratch[8];
        int n = SYS(read, 0, b, 16);
        if (n <= 0 || (n == 1 && b[0] == 'q')) break;
        out("\r\x1b[K");                           // start of line, clear it
        out(key_name(b, n, scratch)); out("  bytes:");
        for (int i = 0; i < n; i++) { out(" "); num((unsigned char)b[i]); }
    }
    out("\x1b[?25h");
    tcsetattr(0, TCSAFLUSH, &saved);
    nl();
}

__attribute__((export_name("trtos_start")))
void trtos_start(void) {
    if (!isatty(0) || tcgetattr(0, &saved) < 0) { SYS(write, 2, "termdemo: stdin is not a terminal\n", 34); SYS(exit, 1, 0, 0); }
    sgr(1); out("termdemo"); reset(); out(" - what this terminal can do"); nl();
    styles();
    colors16();
    colors256();
    addressing();
    queries();
    line_mode();
    raw_mode();
    out("bye"); nl();
    SYS(exit, 0, 0, 0);
}
