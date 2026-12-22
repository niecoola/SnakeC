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
# LSan Leak Investigation — SDL3 on Wayland

## Status
Root cause isolated: external Wayland EGL/GLES initialization. Not an application bug.

## Summary
ASan/LSan reports a fixed-size leak of 6509 bytes in 135 allocations. The report is
triggered by loading the EGL/GLES libraries through SDL's Wayland video backend. It is a
one-time initialization allocation in the external EGL/GLES stack, not in game code and
not per-frame.

## Environment
- OS: Fedora Linux 44, x86_64 (Wayland session)
- SDL3: 3.4.22
- Compiler: gcc 16.2.1
- Sanitizer: libasan.so.8 (ASan + LSan)

## Isolation
| Test | Result |
|---|---|
| SDL_Init + SDL_Quit | Clean |
| + window create/destroy | Clean |
| + renderer create/destroy (no loop) | 6509 B / 135 |
| 1 / 60 / 600 frames | Same 6509 B / 135 |
| renderer = opengl / software | Same |
| SDL_GL_LoadLibrary(NULL) + unload (no window/renderer) | Same 6509 B / 135 |
| SDL_VIDEO_DRIVER=x11 | Clean |

## Key findings
1. Minimal trigger is SDL_GL_LoadLibrary under Wayland; no window, renderer, or game logic needed.
2. Wayland-specific: forcing X11 produces no report.
3. The software renderer does NOT avoid it. SW_CreateRenderer -> SDL_GetWindowSurface ->
   SDL_CreateWindowFramebuffer -> SDL_CreateWindowTexture -> internal SDL_CreateRenderer ->
   GL_CreateRenderer -> SDL_GL_LoadLibrary -> Wayland_GLES_LoadLibrary -> SDL_EGL_LoadLibraryInternal.
   SDL's window-surface path creates an internal GL renderer, loading EGL even for software.
4. Constant totals across frame counts and __pthread_once indicate one-time initialization.
5. Allocating frames are in an external module (<unknown module>) called from
   SDL_EGL_LoadLibraryInternal — the EGL/GLES implementation (e.g. Mesa/libglvnd). SDL is the
   caller, not the owner.

## Conclusion
The report originates from one-time allocations made while loading EGL/GLES on Wayland. It is
external to the application. Application SDL cleanup (SDL_DestroyRenderer / SDL_DestroyWindow /
SDL_Quit) is correct. No application code change is warranted.

## Minimal repro
    #include <SDL3/SDL.h>
    int main(void) {
        if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
        if (!SDL_GL_LoadLibrary(NULL)) { SDL_Quit(); return 1; }
        SDL_GL_UnloadLibrary();
        SDL_Quit();
        return 0;
    }

Build/run:
    gcc -o labD labD.c -std=c11 -Wall -Wextra -g -fno-omit-frame-pointer -fsanitize=address -lSDL3
    ASAN_OPTIONS=fast_unwind_on_malloc=0:malloc_context_size=50:symbolize=1 ./labD

## Policy
- Keep ASan enabled to catch real application memory errors.
- For clean leak output: run under X11 (SDL_VIDEO_DRIVER=x11), or use a targeted suppression
  (leak:SDL_EGL_LoadLibraryInternal) with fast_unwind_on_malloc=0.
- Do not free SDL/EGL internals or remove SDL_Quit to silence the report.

## Optional / upstream
- Exact allocating function inside EGL/GLES is not symbolized; identifying it requires
  Mesa/libglvnd debug symbols and is upstream territory.
