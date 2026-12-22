# LSan Leak Investigation — SDL3 on Wayland

## Status

Root cause isolated: one-time EGL/GLES initialization on the Wayland backend.
External to the application — not a game-logic bug.

## Summary

AddressSanitizer/LeakSanitizer reports a fixed-size leak of **6509 bytes in 135 allocations**.
The report is triggered by loading the EGL/GLES libraries through SDL's Wayland video backend.
It appears in the full Snake game and in a minimal repro that only calls `SDL_GL_LoadLibrary`.
It does not appear under X11.

## Environment

| Component | Version |
|---|---|
| OS | Fedora Linux 44, x86_64 |
| Session | Wayland |
| Compiler | gcc 16.2.1 |
| SDL3 | 3.4.22-1.fc44 |
| libglvnd | 1.7.0-9.fc44 |
| libglvnd-egl / libglvnd-gles | 1.7.0-9.fc44 |
| mesa-libEGL | 26.3.2-3.fc44 |
| Sanitizer runtime | libasan.so.8 (ASan + LSan) |

## Isolation

| Test | Result |
|---|---|
| A: `SDL_Init` + `SDL_Quit` | Clean |
| B: A + window create/destroy | Clean |
| C0: B + renderer create/destroy, no loop | 6509 B / 135 |
| C1 / C60 / C600: 1 / 60 / 600 frames | Same 6509 B / 135 |
| Renderer `opengl` vs `software` | Same |
| D: `SDL_GL_LoadLibrary(NULL)` + unload, no window/renderer | Same 6509 B / 135 |
| `SDL_VIDEO_DRIVER=x11` | Clean |

## Key findings

1. **Minimal trigger is `SDL_GL_LoadLibrary` under Wayland.** Lab D reproduces the exact
   report with no window, no renderer, and no rendering calls.
2. **Wayland-specific.** Forcing X11 produces no report.
3. **The `software` renderer does not avoid it.** See the call chain below.
4. **One-time, not per-frame.** Totals are identical for 1 and 600 frames, and the allocation
   stacks contain `__pthread_once`.
5. **SDL is the caller, not the owner.** The allocating frames sit in an `<unknown module>`
   reached from `SDL_EGL_LoadLibraryInternal`, i.e. inside the EGL/GLES implementation
   (libglvnd dispatch and/or the Mesa EGL vendor). The module is unnamed because it has
   already been unloaded when LSan scans at exit.

### Why the software renderer also loads EGL

```text
SW_CreateRenderer
  -> SDL_GetWindowSurface
    -> SDL_CreateWindowFramebuffer
      -> SDL_CreateWindowTexture
        -> SDL_CreateRenderer      (internal)
          -> GL_CreateRenderer
            -> SDL_GL_LoadLibrary
              -> Wayland_GLES_LoadLibrary
                -> SDL_EGL_LoadLibraryInternal
```

SDL's window-surface path creates an internal GL renderer, which loads EGL even when the
software renderer is requested.

## Conclusion

The report comes from one-time allocations performed while initializing EGL/GLES on Wayland.
It is external to the application, bounded (about 6.4 KB once per process), and does not grow
with play time. Application cleanup (`SDL_DestroyRenderer` / `SDL_DestroyWindow` / `SDL_Quit`)
is correct. **No application code change is warranted.**

## Minimal repro

```c
#include <SDL3/SDL.h>

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    if (!SDL_GL_LoadLibrary(NULL)) { SDL_Quit(); return 1; }
    SDL_GL_UnloadLibrary();
    SDL_Quit();
    return 0;
}
```

Build and run:

```bash
gcc -o labD labD.c -std=c11 -Wall -Wextra -g -fno-omit-frame-pointer -fsanitize=address -lSDL3

ASAN_OPTIONS=fast_unwind_on_malloc=0:malloc_context_size=50:symbolize=1 ./labD
```

## Policy

- Keep ASan enabled; it still catches real application memory errors.
- For clean leak output, either run under X11 (`SDL_VIDEO_DRIVER=x11 ./snake`) or use a
  targeted suppression (below).
- Never free SDL/EGL internals or drop `SDL_Quit()` to silence the report.

### Targeted suppression

`lsan.supp`:

```text
leak:SDL_EGL_LoadLibraryInternal
```

Run (slow unwind is required so the SDL frames are captured and can be matched):

```bash
ASAN_OPTIONS=fast_unwind_on_malloc=0:malloc_context_size=50 \
LSAN_OPTIONS=suppressions=lsan.supp ./snake
```

Validate the filter: temporarily add an intentional `malloc(1234)` without `free()` and
confirm LSan still reports it. Remove the test afterwards.


## Vendor isolation (decisive)

Runs executed separately, same binary, same ASan flags.

| Vendor | GL load | Leak check while loaded | Exit-time report | Exit code |
|---|---|---|---|---|
| Mesa only (`50_mesa.json`) | Success | 0 | None | 0 |
| NVIDIA only (`10_nvidia.json`) | Failed: "Could not get EGL display" | not reached | 6509 B / 135 | 1 |

The NVIDIA run executed *less* work (it aborted before acquiring an EGL display) yet still
produced the full 135-allocation signature. The Mesa run completed the full load/unload cycle
and produced no report. This rules out "Mesa looked clean because it did less work".

## Final conclusion

The allocations originate in the NVIDIA proprietary EGL vendor stack
(`libEGL_nvidia.so.0` / `libnvidia-eglcore.so.620.85.02`, driver 620.85.02), during one-time
library initialization (`__pthread_once`), reached through libglvnd from SDL's Wayland EGL path.

Ruled out by experiment: application code, SDL itself, libglvnd dispatch, Mesa EGL vendor,
and per-frame/rendering behaviour.

Wayland-specific: the NVIDIA Wayland EGL external platform path is not used under X11,
which matches X11 being clean.

## Open items (not blockers)
- Whether the NVIDIA blocks are still reachable while the library is mapped (unload artifact)
  versus genuinely lost was not determined; the NVIDIA run aborted before that check.
- No fix available via current Fedora packages. The NVIDIA EGL vendor is closed source;
  any fix must come from NVIDIA.

## Engineering decision (final)
- No application code change.
- Keep ASan enabled; use the validated `leak:SDL_EGL_LoadLibraryInternal` suppression
  (`make audit`) so application leaks remain visible.
- Investigation closed.
