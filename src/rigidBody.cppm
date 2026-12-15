module;
export module rigidBody;

import std;

// Temporary handle into World's SoA arrays. Copying it copies the references,
// so writes go straight to the vectors. Don't store it: any addBody() can
// reallocate the vectors and leave it dangling.
export struct BodyRef {
  float &posX;
  float &posY;
  float &invMass;
  float &velX;
  float &velY;
  float &forceX;
  float &forceY;
  float &restitution;
};

//! For the intents of this project we will never remove a rigidbody
export struct World {
  // Basic Data used in Hot Loops
  //* Organized like this cuz it allows for SIMD optimizations. Will regret later 👍
  std::vector<float> posX{};
  std::vector<float> posY{};
  std::vector<float> invMass{};
  std::vector<float> velX{};
  std::vector<float> velY{};
  std::vector<float> forceX{};
  std::vector<float> forceY{};
  std::vector<float> restitution{};

  static constexpr float RADIUS = 2.f;
  static constexpr float GRAVITY = 100.f; //* take one pixel as 1dm

  int addBody(float x = 0.f, float y = 0.f, float mass = 1.f, float vx = 0.f, float vy = 0.f, float restitution = 1.f) {
    // Already Regretting
    posX.push_back(x);
    posY.push_back(y);
    invMass.push_back(mass > 0.f ? 1.f / mass : 0.f);
    velX.push_back(vx);
    velY.push_back(vy);
    forceX.push_back(0.f);
    forceY.push_back(0.f);
    this->restitution.push_back(restitution);
    return static_cast<int>(posX.size()) - 1;
  }

  std::size_t size() const {
    return posX.size();
  }

  // Allows cleaner syntax elsewhere
  BodyRef operator[](std::size_t i) {
    return {posX[i], posY[i], invMass[i], velX[i], velY[i], forceX[i], forceY[i], restitution[i]};
  }
};