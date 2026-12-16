export module CONSTANTS;

import std;

export {
  inline constexpr float TICKTIME = 1.f / 120.f;
  inline constexpr float GRAVITY = 1000.f;
  inline constexpr float RADIUS = 10.f;
  inline constexpr float REST_THRESHOLD = 5.f;
  inline constexpr float WORLD_W = 1280.f;
  inline constexpr float WORLD_H = 720.f;
  inline constexpr int SOLVER_ITERATIONS = 8;
  inline constexpr std::size_t MAX_BODIES = 3000;
  inline constexpr float SPAWN_INTERVAL = 0.01f;
}