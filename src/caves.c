#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Window dimensions
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

// Cave dimensions
#define CAVE_WIDTH 100
#define CAVE_HEIGHT 75
#define CELL_SIZE 8

// Cave generation parameters
#define INITIAL_WALL_CHANCE                                                    \
  45 // Percentage chance of a cell being a wall initially
#define BIRTH_LIMIT                                                            \
  4 // A cell becomes a wall if it has this many or more neighbors
#define DEATH_LIMIT                                                            \
  3 // A cell becomes empty if it has fewer than this many neighbors
#define SIMULATION_STEPS                                                       \
  5 // Number of times to apply the cellular automata rules

// Cave cells state
typedef enum { CELL_EMPTY = 0, CELL_WALL = 1 } CellType;

// Global variables
CellType cave[CAVE_HEIGHT][CAVE_WIDTH];
CellType new_cave[CAVE_HEIGHT][CAVE_WIDTH];
bool running = true;
bool auto_update = false;
int step_count = 0;
int wall_chance = INITIAL_WALL_CHANCE;
int birth_limit = BIRTH_LIMIT;
int death_limit = DEATH_LIMIT;
int simulation_steps = SIMULATION_STEPS;

// Function prototypes
void initialize_cave();
void update_cave();
int count_wall_neighbors(int x, int y);
void render_cave(SDL_Renderer *renderer);
void handle_events();
void print_usage();

int main(int argc, char *argv[]) {
  // Initialize random number generator
  srand(time(NULL));

  // Initialize SDL
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
    return 1;
  }

  // Create window
  SDL_Window *window = SDL_CreateWindow(
      "Procedural Cave Generator", SDL_WINDOWPOS_UNDEFINED,
      SDL_WINDOWPOS_UNDEFINED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);

  if (!window) {
    fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }

  // Create renderer
  SDL_Renderer *renderer = SDL_CreateRenderer(
      window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

  if (!renderer) {
    fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }

  // Initialize cave
  initialize_cave();

  // Print usage instructions
  print_usage();

  // Main loop
  Uint32 last_time = SDL_GetTicks();
  Uint32 current_time, elapsed_time;
  const int target_fps = 60;
  const Uint32 target_frame_time = 1000 / target_fps;

  while (running) {
    // Calculate frame time
    current_time = SDL_GetTicks();
    elapsed_time = current_time - last_time;

    // Handle events
    handle_events();

    // Auto-update if enabled
    if (auto_update && elapsed_time > 300) { // Update every 300ms
      update_cave();
      step_count++;
      last_time = current_time;
    }

    // Clear screen
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // Render cave
    render_cave(renderer);

    // Render step count
    char step_text[32];
    sprintf(step_text, "Steps: %d", step_count);

    // Present renderer
    SDL_RenderPresent(renderer);

    // Cap frame rate
    if (elapsed_time < target_frame_time) {
      SDL_Delay(target_frame_time - elapsed_time);
    }
  }

  // Cleanup
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return 0;
}

void initialize_cave() {
  // Reset step count
  step_count = 0;

  // Fill cave with random walls
  for (int y = 0; y < CAVE_HEIGHT; y++) {
    for (int x = 0; x < CAVE_WIDTH; x++) {
      // More walls around the edges
      if (x == 0 || y == 0 || x == CAVE_WIDTH - 1 || y == CAVE_HEIGHT - 1) {
        cave[y][x] = CELL_WALL;
      } else {
        // Random walls elsewhere
        cave[y][x] = (rand() % 100 < wall_chance) ? CELL_WALL : CELL_EMPTY;
      }
    }
  }
}

void update_cave() {
  // Apply cellular automata rules

  // Copy current state to new_cave
  for (int y = 0; y < CAVE_HEIGHT; y++) {
    for (int x = 0; x < CAVE_WIDTH; x++) {
      // First, make sure the edges stay as walls
      if (x == 0 || y == 0 || x == CAVE_WIDTH - 1 || y == CAVE_HEIGHT - 1) {
        new_cave[y][x] = CELL_WALL;
        continue;
      }

      // Count wall neighbors
      int wall_neighbors = count_wall_neighbors(x, y);

      // Apply rules
      if (cave[y][x] == CELL_WALL) {
        // Cell is currently a wall
        new_cave[y][x] =
            (wall_neighbors >= death_limit) ? CELL_WALL : CELL_EMPTY;
      } else {
        // Cell is currently empty
        new_cave[y][x] =
            (wall_neighbors > birth_limit) ? CELL_WALL : CELL_EMPTY;
      }
    }
  }

  // Swap caves
  for (int y = 0; y < CAVE_HEIGHT; y++) {
    for (int x = 0; x < CAVE_WIDTH; x++) {
      cave[y][x] = new_cave[y][x];
    }
  }
}

int count_wall_neighbors(int x, int y) {
  int count = 0;

  // Check all 8 surrounding cells
  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      // Skip the cell itself
      if (dx == 0 && dy == 0)
        continue;

      // Calculate neighbor coordinates
      int nx = x + dx;
      int ny = y + dy;

      // Check if neighbor is within bounds
      if (nx >= 0 && nx < CAVE_WIDTH && ny >= 0 && ny < CAVE_HEIGHT) {
        // Count if neighbor is a wall
        if (cave[ny][nx] == CELL_WALL) {
          count++;
        }
      } else {
        // Treat out-of-bounds as walls
        count++;
      }
    }
  }

  return count;
}

void render_cave(SDL_Renderer *renderer) {
  // Render cave cells
  for (int y = 0; y < CAVE_HEIGHT; y++) {
    for (int x = 0; x < CAVE_WIDTH; x++) {
      // Calculate cell position
      SDL_Rect cell_rect = {x * CELL_SIZE, y * CELL_SIZE, CELL_SIZE, CELL_SIZE};

      // Set cell color based on type
      if (cave[y][x] == CELL_WALL) {
        // Wall cells are gray
        SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
      } else {
        // Empty cells are dark blue
        SDL_SetRenderDrawColor(renderer, 10, 10, 40, 255);
      }

      // Draw cell
      SDL_RenderFillRect(renderer, &cell_rect);
    }
  }

  // Draw parameters on screen
  SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
  char param_text[128];
  sprintf(param_text,
          "Wall Chance: %d%%  Birth Limit: %d  Death Limit: %d  Steps: %d  %s",
          wall_chance, birth_limit, death_limit, step_count,
          auto_update ? "AUTO" : "MANUAL");

  // Would need SDL_ttf for proper text rendering
  // For this simple example, we'll skip actual text rendering
}

void handle_events() {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    switch (event.type) {
    case SDL_QUIT:
      running = false;
      break;

    case SDL_KEYDOWN:
      switch (event.key.keysym.sym) {
      case SDLK_ESCAPE:
        running = false;
        break;
      case SDLK_SPACE:
        update_cave();
        step_count++;
        break;
      case SDLK_r:
        initialize_cave();
        break;
      case SDLK_a:
        auto_update = !auto_update;
        break;
      case SDLK_UP:
        wall_chance = (wall_chance < 90) ? wall_chance + 5 : 90;
        break;
      case SDLK_DOWN:
        wall_chance = (wall_chance > 10) ? wall_chance - 5 : 10;
        break;
      case SDLK_RIGHT:
        birth_limit = (birth_limit < 7) ? birth_limit + 1 : 7;
        break;
      case SDLK_LEFT:
        birth_limit = (birth_limit > 1) ? birth_limit - 1 : 1;
        break;
      case SDLK_PERIOD:
        death_limit = (death_limit < 7) ? death_limit + 1 : 7;
        break;
      case SDLK_COMMA:
        death_limit = (death_limit > 1) ? death_limit - 1 : 1;
        break;
      }
      break;
    }
  }
}

void print_usage() {
  printf("Procedural Cave Generator\n");
  printf("-------------------------\n");
  printf("Controls:\n");
  printf("  SPACE - Step simulation\n");
  printf("  R     - Reset cave\n");
  printf("  A     - Toggle auto-update\n");
  printf("  UP    - Increase initial wall chance\n");
  printf("  DOWN  - Decrease initial wall chance\n");
  printf("  RIGHT - Increase birth limit\n");
  printf("  LEFT  - Decrease birth limit\n");
  printf("  .     - Increase death limit\n");
  printf("  ,     - Decrease death limit\n");
  printf("  ESC   - Quit\n");
}
