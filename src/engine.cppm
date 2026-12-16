export module engine;

import rigidBody;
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
  for (std::size_t i = 0; i < world.size(); ++i) {
    integrate(world[i]);
  }
}
