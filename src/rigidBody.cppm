export module rigidBody;

import std;
import CONSTANTS;

// Temporary handle into World's SoA arrays. Do not store anywhere.
//* ID is the index of this object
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

  int addBody(float x = 0.f, float y = 0.f, float mass = 1.f, float vx = 0.f,
              float vy = 0.f, float restitution = 0.8f) {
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

  inline std::size_t size() const { return posX.size(); }

  // Allows cleaner syntax elsewhere, dont touch, just update the end if ever
  // need to add attributes.
  inline BodyRef operator[](std::size_t i) {
    return {posX[i], posY[i],   invMass[i], velX[i],
            velY[i], forceX[i], forceY[i],  restitution[i]};
  }
};

// basic physics
export inline void integrate(BodyRef b) {
  b.velX += b.forceX * b.invMass * TICKTIME;
  b.velY += (b.forceY + GRAVITY) * b.invMass * TICKTIME;

  b.posX += b.velX * TICKTIME;
  b.posY += b.velY * TICKTIME;
}

inline float bounced(float v, float e) {
  const float r = -v * e;
  return std::abs(r) < REST_THRESHOLD ? 0.f : r;
}

// stupid clang wont vectorize unless i can prove no aliasing
inline void resolveWallsSoA(std::size_t n, float *__restrict posX,
                            float *__restrict posY, float *__restrict velX,
                            float *__restrict velY,
                            const float *__restrict restitution) {
  for (std::size_t i = 0; i < n; ++i) {
    const float x = posX[i];
    const float y = posY[i];
    const float vx = velX[i];
    const float vy = velY[i];
    const float e = restitution[i];

    // collision check
    const bool hitX =
        (x > WORLD_W - RADIUS && vx > 0.f) || (x < RADIUS && vx < 0.f);
    const bool hitY =
        (y > WORLD_H - RADIUS && vy > 0.f) || (y < RADIUS && vy < 0.f);

    posX[i] = std::clamp(x, RADIUS, WORLD_W - RADIUS);
    posY[i] = std::clamp(y, RADIUS, WORLD_H - RADIUS);
    velX[i] = hitX ? bounced(vx, e) : vx;
    velY[i] = hitY ? bounced(vy, e) : vy;
  }
}

export inline void resolveWalls(World &w) {
  // cause i need __restrict to prove to the compiler that there are no pointer
  // aliasing.
  resolveWallsSoA(w.size(), w.posX.data(), w.posY.data(), w.velX.data(),
                  w.velY.data(), w.restitution.data());
}

// one row of the pair matrix: body i vs every body after it
inline void collideRow(std::size_t i, std::size_t n, float *__restrict posX,
                       float *__restrict posY, float *__restrict velX,
                       float *__restrict velY, const float *__restrict invMass,
                       const float *__restrict restitution) {
  // snapshot of body i, read once so the loop doesnt touch posX[i] etc
  const float px = posX[i];
  const float py = posY[i];
  const float vx = velX[i];
  const float vy = velY[i];
  const float im1 = invMass[i];
  const float e1 = restitution[i];

  constexpr float minDist = RADIUS + RADIUS;

  //* body i's corrections get summed here and applied after the loop
  //! this is what lets clang vectorize(at least the inner loop)
  float dPx = 0.f, dPy = 0.f, dVx = 0.f, dVy = 0.f;

  for (std::size_t j = i + 1; j < n; ++j) {
    const float im2 = invMass[j];

    const float dx = px - posX[j];
    const float dy = py - posY[j];
    // distance^2 to compare weather there is a collision at all
    const float distSq = dx * dx + dy * dy;
    const float invMassSum = im1 + im2;

    // literally a bool for colliding and movable
    //* (sum checks for at least one movable)
    const float hit =
        (distSq < minDist * minDist && invMassSum > 0.f) ? 1.f : 0.f;

    const float dist = std::sqrt(distSq);

    //! clamped to not screw up calculations
    const float safeDist = std::max(dist, 1e-6f);
    const float safeSum = std::max(invMassSum, 1e-6f);

    //! concentric circles have no direction (dx,dy = 0,0) and identical gravity
    //! so they'd never separate. fall back to pushing straight up (0,-1) in
    //! order to seperate
    const bool concentric = dist <= 1e-6f;
    const float nx = concentric ? 0.f : dx / safeDist;
    const float ny = concentric ? -1.f : dy / safeDist;

    //* multiplying by "hit" zeroes everything below for pairs that arent
    // touching or immobile pairs
    const float overlap = (minDist - dist) * hit;

    // basic physics just reason it out 👍
    const float share1 = im1 / safeSum;
    const float share2 = im2 / safeSum;

    // push them apart along the normal, i goes +, j goes -
    dPx += nx * overlap * share1;
    dPy += ny * overlap * share1;
    posX[j] -= nx * overlap * share2;
    posY[j] -= ny * overlap * share2;

    // relative velocity along the normal, negative means closing in
    const float rvx = vx - velX[j];
    const float rvy = vy - velY[j];
    const float vn = rvx * nx + rvy * ny;
    const float approaching = vn < 0.f ? 1.f : 0.f;

    //* bounciness of a pair is the less bouncy of the two
    const float e = std::min(e1, restitution[j]);
    //* impulse, zeroed if not touching or already moving apart
    const float jImp = -(1.f + e) * vn / safeSum * hit * approaching;

    dVx += jImp * im1 * nx;
    dVy += jImp * im1 * ny;
    velX[j] -= jImp * im2 * nx;
    velY[j] -= jImp * im2 * ny;
  }

  // finally apply body i's summed corrections
  posX[i] = px + dPx;
  posY[i] = py + dPy;
  velX[i] = vx + dVx;
  velY[i] = vy + dVy;
}

export inline void solveCollisions(World &w) {
  const std::size_t n = w.size();
  // loops through every element then loops through every remaining element in a
  // SIMD loop
  for (std::size_t i = 0; i < n; ++i) {
    collideRow(i, n, w.posX.data(), w.posY.data(), w.velX.data(), w.velY.data(),
               w.invMass.data(), w.restitution.data());
  }
}
