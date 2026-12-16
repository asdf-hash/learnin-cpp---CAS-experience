#include <cstddef>
#include <raylib.h>
import std;
import engine;
import CONSTANTS;

const std::array<Color, 21> test{DARKGRAY,  MAROON, ORANGE, DARKGREEN, DARKBLUE, DARKPURPLE, DARKBROWN,
                                 GRAY,      RED,    GOLD,   LIME,      BLUE,     VIOLET,     BROWN,
                                 LIGHTGRAY, PINK,   YELLOW, GREEN,     SKYBLUE,  PURPLE,     BEIGE};

int main() {
  float accumulator = 0.f;
  float spawnTimer = 0.f;
  Engine engine;
  auto &world = engine.world;
  InitWindow(1280, 720, "Physics Sim?");
  engine.Init();

  while (engine.isRunning() && !WindowShouldClose()) {
    //! locks to 20 fps just in case the app is frozen and tries to spawn 1000
    //! updates
    const float frameTime = std::min(GetFrameTime(), 0.05f);
    accumulator += frameTime;
    spawnTimer += frameTime;

    if (spawnTimer >= SPAWN_INTERVAL && world.size() < MAX_BODIES) {
      spawnTimer = 0.f;

      // Only spawn if the spawn point is clear
      bool clear = true;
      // for (std::size_t i = 0; i < world.size(); ++i) {
      //   const float dx = world.posX[i] - RADIUS;
      //   const float dy = world.posY[i] - RADIUS;
      //   if (dx * dx + dy * dy < 4.f * RADIUS * RADIUS) {
      //     clear = false;
      //     break;
      //   }
      // }
      if (clear)
        world.addBody(RADIUS, RADIUS, 1, 300);
    }

    while (accumulator > TICKTIME) {
      engine.Update(TICKTIME);
      accumulator -= TICKTIME;
    }

    // RENDERING
    BeginDrawing();
    ClearBackground(BLACK);
    for (std::size_t i = 0; i < engine.world.size(); ++i) {
      auto b = engine.world[i];
      //! stupid ass raylib uses top left as 0,0 and +x is right, +y is DOWN
      DrawCircleV({b.posX, b.posY}, RADIUS, test[i % 21]);
    }
    EndDrawing();
  }

  CloseWindow();
}
