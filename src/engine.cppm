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

const float TICKTIME = 1.f / 120.f;

bool Engine::Init() {
  running = true;
  return true;
}

void integrate(BodyRef b) {
  b.velX += b.forceX * TICKTIME;
  b.velY += (b.forceY - World::GRAVITY) * TICKTIME;

  b.posX += b.velX * TICKTIME;
  b.posY -= b.velY * TICKTIME;
}

void Engine::Update(float dt) {
  for (std::size_t i = 0; i < world.size(); ++i) {
    integrate(world[i]);
  }
}
