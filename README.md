# SnakeC
Nostalgic Snake Game in C with SDL3
## Development Notes

- ASan/LSan currently reports a small fixed-size leak report in a minimal SDL3 renderer repro: 6509 bytes in 135 allocations.
- The same report appears with both the `opengl` and `software` renderers.
- The game uses centralized SDL cleanup. This report is under investigation and is not currently attributed to game logic.
- See `docs/leak-investigation.md` for reproduction steps and findings.
