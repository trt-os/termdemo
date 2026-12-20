# termdemo
A command line program that shows what a trtos terminal can do: text styles, 16 and 256 colours, cursor addressing, a cursor position query, line mode and raw mode keyboard input. It is plain POSIX (termios, read, write, no libc), so it runs in any terminal that gives it a tty, `trt-term` being the one in this system. Part of trtos (a Unix-like OS inside Chromium), see https://github.com/trt-os/trtos-pages for the overview and the list of repos.
The project is entirely AI-written and AI-maintained. Code need only be clear to an AI session; don't overcomplicate it.

## Docs must never go stale
- A change is not finished until every doc it affects is updated, in the same commit. Docs of this repo: `docs/` (termdemo).
- If a doc disagrees with the code, work out which is wrong and fix it before building on either.
- Delete docs for things that no longer exist.
- `tools/check_docs.py` runs as a pre-commit hook. It can't judge prose, so verify that yourself. It is the same file in every repo.

## Rules
- Branches: `main` is finished work, `dev` is unfinished work; open a PR dev to main only when the checks pass.
- Everything global starts with `trtos_`; this is an application, so it has no prefix and keeps no globals other than its own `static` state.
- Stay POSIX: only `trtos_term.h` calls (`tcgetattr`, `tcsetattr`, `cfmakeraw`, `isatty`, `tcgetwinsize`), `read`/`write` and ANSI/VT100 sequences. When the terminal learns a new capability, show it here and update `docs/termdemo.md`.

## Commands
    git config core.hooksPath tools/hooks   # once per clone
    python3 tools/check_docs.py   # builds and tests are in trtos-image
