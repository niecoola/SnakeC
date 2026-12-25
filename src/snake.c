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

static bool handle_events(GameState* s) {
  SDL_Event event;
  bool quit = false;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_EVENT_QUIT) {
      quit = true;
    } else if (event.type == SDL_EVENT_KEY_DOWN) {
      // Record intent only; the tick applies it.
      switch (event.key.key) {
        case SDLK_RIGHT:
        case SDLK_D:
          s->pending = DIR_RIGHT;
          s->has_pending = true;
          break;
        case SDLK_LEFT:
        case SDLK_A:
          s->pending = DIR_LEFT;
          s->has_pending = true;
          break;
        case SDLK_UP:
        case SDLK_W:
          s->pending = DIR_UP;
          s->has_pending = true;
          break;
        case SDLK_DOWN:
        case SDLK_S:
          s->pending = DIR_DOWN;
          s->has_pending = true;
          break;
        case SDLK_ESCAPE:
          quit = true;
          break;
      }
    }
  }
  return quit;
}

static void update_game(GameState* s) {
  Uint64 now = SDL_GetTicks();
  if (!s->game_over && now - s->last_tick >= TICK_MS) {
    s->last_tick += TICK_MS;

    if (s->has_pending) {
      if (!is_opposite(s->dir, s->pending)) {
        s->dir = s->pending;
      }
      s->has_pending = false;
    }

    int nx = s->head.x;
    int ny = s->head.y;

    // Advance the head by one cell in the current s->dir
    switch (s->dir) {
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
      s->game_over = true;
    } else {
      s->head.x = nx;
      s->head.y = ny;
    }
  }
}

static void render_game(SDL_Renderer* r, const GameState* s) {
  // Set color background (Example dark blue / RGB 30, 30, 50)
  SDL_SetRenderDrawColor(r, 30, 30, 50, 255);

  SDL_RenderClear(r);

  SDL_SetRenderDrawColor(r, 0, 255, 0, 255);

  SDL_FRect head_rect;
  head_rect.w = CELL_SIZE;
  head_rect.h = CELL_SIZE;
  head_rect.x = s->head.x * CELL_SIZE;
  head_rect.y = s->head.y * CELL_SIZE;

  SDL_RenderFillRect(r, &head_rect);

  // Present the backbuffer to the screen
  SDL_RenderPresent(r);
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

  state.last_tick = SDL_GetTicks();

  // Game loop: input -> update -> render
  while (!done) {
    if (handle_events(&state)) done = true;
    update_game(&state);

    render_game(renderer, &state);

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
