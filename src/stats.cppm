module;
#include <raylib.h>
export module stats;

import std;

export class FrameStats {
public:
  void beginCpu() {
    start = std::chrono::steady_clock::now();
  }

  void endCpu() {
    const std::chrono::duration<float, std::milli> elapsed = std::chrono::steady_clock::now() - start;
    cpuMs = smooth(cpuMs, elapsed.count());
  }

  void draw(int x, int y) {
    frameMs = smooth(frameMs, GetFrameTime() * 1000.f);
    DrawText(std::format("CPU:   {:.2f} ms", cpuMs).c_str(), x, y, 20, RAYWHITE);
    // frame time is obtained from raylib
    DrawText(std::format("Frame: {:.2f} ms", frameMs).c_str(), x, y + 24, 20, RAYWHITE);
  }

private:
  static float smooth(float prev, float sample) {
    return prev == 0.f ? sample : prev + (sample - prev) * 0.05f;
  }

  std::chrono::steady_clock::time_point start{};
  float cpuMs = 0.f;
  float frameMs = 0.f;
};
