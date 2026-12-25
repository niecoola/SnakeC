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

typedef struct {
  Cell head;
  Direction dir;
  Direction pending;
  bool has_pending;
  bool game_over;
  Uint64 last_tick;

} GameState;

static bool handle_events(GameState* s);
static void update_game(GameState* s);
static void render_game(SDL_Renderer* r, const GameState* s);

static bool is_opposite(Direction a, Direction b) {
  switch (a) {
    case DIR_UP:
      return b == DIR_DOWN;
    case DIR_DOWN:
      return b == DIR_UP;
    case DIR_LEFT:
      return b == DIR_RIGHT;
    case DIR_RIGHT:
      return b == DIR_LEFT;
  }
  return false;
}

int main(void) {
  int exit_code = 1;

  SDL_Window* window = NULL;
  SDL_Renderer* renderer = NULL;
  bool done = false;

  GameState state = {
      .head = {COLUMNS / 2, ROWS / 2},
      .dir = DIR_RIGHT,
      .pending = DIR_RIGHT,
      .has_pending = false,
      .game_over = false,
  };

  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "System failed to initialize: %s\n",
                 SDL_GetError());
    goto cleanup;
  }

  window = SDL_CreateWindow("Snake", WIDTH, HEIGHT, 0);

  if (window == NULL) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n",
                 SDL_GetError());
    goto cleanup;
  }

  // Best-effort centering; some window managers ignore this
  SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

  SDL_RaiseWindow(window);

  renderer = SDL_CreateRenderer(window, NULL);

  // Renderer creation failed; cleanup handles all acquired resources.
  if (renderer == NULL) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create renderer: %s\n",
                 SDL_GetError());
    goto cleanup;
  }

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
            state.pending = DIR_RIGHT;
            state.has_pending = true;
            break;
          case SDLK_LEFT:
          case SDLK_A:
            state.pending = DIR_LEFT;
            state.has_pending = true;
            break;
          case SDLK_UP:
          case SDLK_W:
            state.pending = DIR_UP;
            state.has_pending = true;
            break;
          case SDLK_DOWN:
          case SDLK_S:
            state.pending = DIR_DOWN;
            state.has_pending = true;
            break;
          case SDLK_ESCAPE:
            done = true;
            break;
        }
      }
    }

    Uint64 now = SDL_GetTicks();
    if (!state.game_over && now - state.last_tick >= TICK_MS) {
      state.last_tick += TICK_MS;

      if (state.has_pending) {
        if (!is_opposite(state.dir, state.pending)) {
          state.dir = state.pending;
        }
        state.has_pending = false;
      }

      int nx = state.head.x;
      int ny = state.head.y;

      // Advance the head by one cell in the current state.direction
      switch (state.dir) {
        case DIR_RIGHT:
          nx += 1;
          break;
        case DIR_LEFT:
          nx -= 1;
          break;
        case DIR_UP:
          ny -= 1;
          break;
        case DIR_DOWN:
          ny += 1;
          break;
      }
      // Validate
      if (nx < 0 || nx >= COLUMNS || ny < 0 || ny >= ROWS) {
        state.game_over = true;
      } else {
        state.head.x = nx;
        state.head.y = ny;
      }
    }

    // Set color background (Example dark blue / RGB 30, 30, 50)
    SDL_SetRenderDrawColor(renderer, 30, 30, 50, 255);

    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);

    SDL_FRect head_rect;
    head_rect.w = CELL_SIZE;
    head_rect.h = CELL_SIZE;
    head_rect.x = state.head.x * CELL_SIZE;
    head_rect.y = state.head.y * CELL_SIZE;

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
