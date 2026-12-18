#include <cstddef>
#include <raylib.h>
import std;
import engine;
import CONSTANTS;
import stats;
import renderer;

int main() {
  float accumulator = 0.f;
  float spawnTimer = 0.f;
  Engine engine;
  FrameStats stats;
  BodyRenderer renderer;
  auto &world = engine.world;

  SetTargetFPS(60);
  InitWindow(1280, 720, "Physics Sim?");
  engine.Init();

  renderer.load();

  while (engine.isRunning() && !WindowShouldClose()) {
    //! clamps incase it tries to spawn 1000 updates
    const float frameTime = std::clamp(GetFrameTime(), TICKTIME / 2, TICKTIME * 2);
    accumulator += frameTime;

    if (world.size() < MAX_BODIES) {
      for (int i = 0; i < 1000; i++)
        world.addBody(RADIUS, RADIUS, 1, 100);
    }

    while (accumulator > TICKTIME) {
      stats.beginCpu();

      engine.Update(TICKTIME);
      accumulator -= TICKTIME;

      stats.endCpu();
    }

    // RENDERING
    BeginDrawing();
    ClearBackground(BLACK);
    renderer.draw(engine.world);
    stats.draw(10, 10);
    EndDrawing();
  }

  renderer.unload();
  CloseWindow();
}
