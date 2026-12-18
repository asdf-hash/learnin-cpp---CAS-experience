export module engine;

import rigidBody;
import CONSTANTS;
import std;

export struct Engine {
  bool Init();
  bool isRunning() {
    return running;
  };
  void Update(float dt);

  World world;

private:
  bool running;
};

module : private;

bool Engine::Init() {
  running = true;
  return true;
}

void Engine::Update(float dt) {
  integrate(world);

  // broadphase, the main part that saves compute from O(n^2) to ~O(n)
  computeCells(world);
  buildCellStart(world);
  scatterSorted(world);

  // need multiple passes to fully seperate each ball from each other.
  for (std::size_t it = 0; it < SOLVER_ITERATIONS; ++it) {
    solveCollisions(world);
    resolveWalls(world);
  }
}
