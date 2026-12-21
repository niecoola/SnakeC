#include <SDL3/SDL.h>
#include <stdbool.h>

#define WIDTH 900
#define HEIGHT 600
#define CELL_SIZE 15

#define ROWS (HEIGHT / CELL_SIZE)
#define COLUMNS (WIDTH / CELL_SIZE)

#define FRAME_DELAY_MS 16

typedef struct {
  int x;
  int y;
} Cell;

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

  // Create window
  window = SDL_CreateWindow("Snake", WIDTH, HEIGHT, 0);

  // Error Handling for Window
  if (window == NULL) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n",
                 SDL_GetError());
    goto cleanup;
  }

  // Force to in centered window
  SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

  // Force appeared in foreground
  SDL_RaiseWindow(window);

  renderer = SDL_CreateRenderer(window, NULL);

  // Error handling for Render!
  if (renderer == NULL) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create renderer: %s\n",
                 SDL_GetError());
    SDL_DestroyWindow(window);
    goto cleanup;
  }

  Cell snake_head;
  snake_head.x = COLUMNS / 2;
  snake_head.y = ROWS / 2;

  // Game loop: input -> update -> render
  while (!done) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT) {
        done = true;
      }
    }
    // Set color background (Example dark blue / RGB 30, 30, 50)
    SDL_SetRenderDrawColor(renderer, 30, 30, 50, 255);

    // Clear screen with color
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);

    SDL_FRect head_rect;
    head_rect.w = CELL_SIZE;
    head_rect.h = CELL_SIZE;
    head_rect.x = snake_head.x * CELL_SIZE;
    head_rect.y = snake_head.y * CELL_SIZE;

    SDL_RenderFillRect(renderer, &head_rect);

    // Print image to screen
    SDL_RenderPresent(renderer);

    SDL_Delay(FRAME_DELAY_MS);
  }

  exit_code = 0;

  // Close, cleanup and destroy the window
cleanup:
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return exit_code;
}
