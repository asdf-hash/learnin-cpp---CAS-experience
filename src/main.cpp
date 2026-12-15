#include <cstddef>
#include <raylib.h>
import std;
import engine;
import CONSTANTS;

int main() {
  float accumulator = 0.f;
  Engine engine;
  auto &world = engine.world;
  InitWindow(1280, 720, "Physics Sim?");
  engine.Init();

  while (engine.isRunning() && !WindowShouldClose()) {
    //! locks to 20 fps just in case the app is frozen and tries to spawn 1000
    //! updates
    accumulator += std::min(GetFrameTime(), 0.05f);

    world.addBody(0, 0, 1, 100);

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
      DrawCircleV({b.posX, b.posY}, RADIUS, WHITE);
    }
    EndDrawing();
  }

  CloseWindow();
}
