export module engine;

export struct Engine {
  bool Init();
  bool isRunning() {
    return !running;
  };
  bool Update();

private:
  bool running;
};

module : private;
bool Engine::Init() {
  running = true;
  return true;
}
