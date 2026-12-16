export module rigidBody;

import std;
import CONSTANTS;

// Temporary handle into World's SoA arrays. Do not store anywhere.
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
  //* Organized like this cuz it allows for SIMD optimizations. Will regret
  // later 👍
  std::vector<float> posX, posY;
  std::vector<float> invMass;
  std::vector<float> velX, velY;
  std::vector<float> forceX, forceY;
  std::vector<float> restitution;

  int addBody(float x = 0.f, float y = 0.f, float mass = 1.f, float vx = 0.f, float vy = 0.f,
              float restitution = 0.8f) {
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

  inline std::size_t size() const {
    return posX.size();
  }

  // Allows cleaner syntax elsewhere, dont touch
  inline BodyRef operator[](std::size_t i) {
    return {posX[i], posY[i], invMass[i], velX[i], velY[i], forceX[i], forceY[i], restitution[i]};
  }
};

inline void bounce(float &v, float e) {
  v = -v * e;
  if (std::abs(v) < REST_THRESHOLD)
    v = 0.f;
}

export inline void integrate(BodyRef b) {
  b.velX += b.forceX * TICKTIME;
  b.velY += (b.forceY + GRAVITY) * TICKTIME;

  b.posX += b.velX * TICKTIME;
  b.posY += b.velY * TICKTIME;

  if ((b.velX > 0 && b.posX > 1280 - RADIUS) || (b.velX < 0 && b.posX < 0 + RADIUS)) {
    b.posX = std::clamp(b.posX, 0.f + RADIUS, 1280.f - RADIUS);
    bounce(b.velX, b.restitution);
  }
  if ((b.velY > 0 && b.posY > 720 - RADIUS) || (b.velY < 0 && b.posY < 0 + RADIUS)) {
    b.posY = std::clamp(b.posY, 0.f + RADIUS, 720.f - RADIUS);
    bounce(b.velY, b.restitution);
  }
}

export inline void collision(BodyRef b1, BodyRef b2) {
}
