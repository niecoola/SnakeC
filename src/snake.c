#include <SDL3/SDL.h>
#include <stdbool.h>

#define WIDTH 900
#define HEIGHT 600
#define CELL_SIZE 15

#define ROWS (HEIGHT / CELL_SIZE)
#define COLUMNS (WIDTH / CELL_SIZE)

#define FRAME_DELAY_MS 16
#define TICK_MS 150

typedef struct {
  int x;
  int y;
} Cell;

typedef enum { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT } Direction;

int main(void) {
  int exit_code = 1;

  SDL_Window* window = NULL;
  SDL_Renderer* renderer = NULL;
  bool done = false;

  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "System failed to initialize: %s\n",
                 SDL_GetError());
    goto cleanup;
  }

  window = SDL_CreateWindow("Snake", WIDTH, HEIGHT, 0);

  // Error Handling for Window
  if (window == NULL) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n",
                 SDL_GetError());
    goto cleanup;
  }

  // Best-effort centering; some window managers ignore this
  SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

  // Optional: request focus. not required for correctness
  SDL_RaiseWindow(window);

  renderer = SDL_CreateRenderer(window, NULL);

  // Renderer creation failed; cleanup handles all acquired resources.
  if (renderer == NULL) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create renderer: %s\n",
                 SDL_GetError());
    goto cleanup;
  }

  Cell snake_head = {COLUMNS / 2, ROWS / 2};
  Direction dir = DIR_RIGHT;
  Uint64 last_tick = SDL_GetTicks();

  // Game loop: input -> update -> render
  while (!done) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT) {
        done = true;
      } else if (event.type == SDL_EVENT_KEY_DOWN) {
        // Record intent only; the tick applies it.
        switch (event.key.key) {
          case SDLK_RIGHT:
          case SDLK_D:
            dir = DIR_RIGHT;
            break;
          case SDLK_LEFT:
          case SDLK_A:
            dir = DIR_LEFT;
            break;
          case SDLK_UP:
          case SDLK_W:
            dir = DIR_UP;
            break;
          case SDLK_DOWN:
          case SDLK_S:
            dir = DIR_DOWN;
            break;
          case SDLK_ESCAPE:
            done = true;
            break;
        }
      }
    }

    Uint64 now = SDL_GetTicks();
    if (now - last_tick >= TICK_MS) {
      last_tick += TICK_MS;

      // Advance the head by one cell in the current direction
      switch (dir) {
        case DIR_RIGHT:
          snake_head.x += 1;
          break;
        case DIR_LEFT:
          snake_head.x -= 1;
          break;
        case DIR_UP:
          snake_head.y -= 1;
          break;
        case DIR_DOWN:
          snake_head.y += 1;
          break;
      }

      // TODO: handle grid edges (M6 will turn this into game over).
    }

    // Set color background (Example dark blue / RGB 30, 30, 50)
    SDL_SetRenderDrawColor(renderer, 30, 30, 50, 255);

    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);

    SDL_FRect head_rect;
    head_rect.w = CELL_SIZE;
    head_rect.h = CELL_SIZE;
    head_rect.x = snake_head.x * CELL_SIZE;
    head_rect.y = snake_head.y * CELL_SIZE;

    SDL_RenderFillRect(renderer, &head_rect);

    // Present the backbuffer to the screen
    SDL_RenderPresent(renderer);

    SDL_Delay(FRAME_DELAY_MS);
  }

  exit_code = 0;

  // Single exit path: release in reverse order of acquisition.
cleanup:
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return exit_code;
}
