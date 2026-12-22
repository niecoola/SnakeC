# SnakeC
Nostalgic Snake Game in C with SDL3

## Development Notes
ASan/LSan reports a known fixed-size leak from SDL3's Wayland EGL/GLES initialization
(external, one-time, not game logic). It does not affect gameplay. See
`docs/leak-investigation.md`. For clean sanitizer output run with `SDL_VIDEO_DRIVER=x11`.
