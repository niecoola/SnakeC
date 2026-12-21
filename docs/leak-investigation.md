# LSan reports a small fixed-size leak in a minimal SDL3 renderer repro

## Summary

AddressSanitizer/LeakSanitizer reports a small fixed-size leak in a minimal SDL3 renderer program. The same report appears in the full Snake game and in a minimal renderer-only repro. The report is identical when using both the `opengl` and `software` renderers.

This is currently treated as a leak report under investigation, not yet as a confirmed application bug or a confirmed SDL bug.

## Environment

- OS: Linux x86_64
- Distro: Fedora 44
- Session type: Wayland
- Compiler: gcc 16.2.1
- SDL3 version: 3.4.22
- Sanitizer runtime: libasan.so.8
- Build flags:

```bash
gcc -o main main.c -std=c11 -Wall -Wextra -g -fno-omit-frame-pointer -fsanitize=address -lSDL3
