module;
export module CONSTANTS;

import std;

export {
  inline constexpr float TICKTIME = 1.f / 120.f;
  inline constexpr float GRAVITY = 1000.f;
  inline constexpr float RADIUS = 3.f;
  inline constexpr float REST_THRESHOLD = 20.f;
  inline constexpr float WORLD_W = 1280.f;
  inline constexpr float WORLD_H = 720.f;
  // low values almost seem to introduce elastic potential energy
  inline constexpr int SOLVER_ITERATIONS = 8; // 7 seems good, 8 is better
  // 15000 is the limit for a single thread on a 12400f running at 4ghz with gcc -o3
  inline constexpr std::size_t MAX_BODIES = 15000;
  inline constexpr float deformity = .5f;

  inline constexpr std::size_t cell_size = static_cast<std::size_t>(RADIUS) * 2;
  static_assert(cell_size > 0, "RADIUS must be positive");
  // ts is optimal, its constexpr anyways.
  inline constexpr std::size_t grid_cols = (static_cast<std::size_t>(WORLD_W) + cell_size - 1) / cell_size;
  inline constexpr std::size_t grid_rows = (static_cast<std::size_t>(WORLD_H) + cell_size - 1) / cell_size;
  inline constexpr std::size_t gridCount = grid_cols * grid_rows;
}
