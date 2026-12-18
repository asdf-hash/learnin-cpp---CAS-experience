export module rigidBody;

import std;
import CONSTANTS;

// Temporary handle into World's SoA arrays. Do not store anywhere.
//* ID is NO LONGER the index of this object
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

  // grid to reduce checks
  std::vector<std::uint32_t> cellOf; // cellOf[i] = cell object i is in
  std::vector<std::uint32_t> cellStart = std::vector<std::uint32_t>(gridCount + 1);
  std::vector<std::uint32_t> cursor = std::vector<std::uint32_t>(gridCount + 1);

  // js a cool color thing so i can see rainbows
  // std::vector<std::uint8_t> colorIdx;

  // scatter scratch
  std::vector<std::uint32_t> dst;
  std::vector<float> tmpF;
  std::vector<std::uint8_t> tmpU8;
  std::vector<std::uint32_t> tmpU32;

  int addBody(float x = 0.f, float y = 0.f, float mass = 1.f, float vx = 0.f, float vy = 0.f,
              //! v dont change too much, they either sink into each other or will never settle down
              float restitution = .8f) {
    // Already Regretting
    posX.push_back(x);
    posY.push_back(y);
    invMass.push_back(mass > 0.f ? 1.f / mass : 0.f);
    velX.push_back(vx);
    velY.push_back(vy);
    forceX.push_back(0.f);
    forceY.push_back(0.f);
    this->restitution.push_back(restitution);

    // colorIdx.push_back(static_cast<std::uint8_t>(posX.size() % 21));

    return static_cast<int>(posX.size()) - 1;
  }

  inline std::size_t size() const {
    return posX.size();
  }

  // Allows cleaner syntax elsewhere, dont touch, just update the end if ever
  // need to add attributes.
  inline BodyRef operator[](std::size_t i) {
    return {posX[i], posY[i], invMass[i], velX[i], velY[i], forceX[i], forceY[i], restitution[i]};
  }
};

inline void integrateSoA(std::size_t n, float *__restrict posX, float *__restrict posY, float *__restrict velX,
                         float *__restrict velY, const float *__restrict invMass) {
  for (std::size_t i = 0; i < n; ++i) {
    velY[i] += invMass[i] * GRAVITY * TICKTIME;
    posX[i] += velX[i] * TICKTIME;
    posY[i] += velY[i] * TICKTIME;
  }
}

export inline void integrate(World &w) {
  integrateSoA(w.size(), w.posX.data(), w.posY.data(), w.velX.data(), w.velY.data(), w.invMass.data());
}

inline float bounced(float v, float e) {
  const float r = -v * e;
  return std::abs(r) < REST_THRESHOLD ? 0.f : r;
}

// stupid clang wont vectorize unless i can prove no aliasing
inline void resolveWallsSoA(std::size_t n, float *__restrict posX, float *__restrict posY, float *__restrict velX,
                            float *__restrict velY, const float *__restrict restitution) {
  for (std::size_t i = 0; i < n; ++i) {
    const float x = posX[i];
    const float y = posY[i];
    const float vx = velX[i];
    const float vy = velY[i];
    const float e = restitution[i];

    // collision check
    const bool hitX = (x > WORLD_W - RADIUS && vx > 0.f) || (x < RADIUS && vx < 0.f);
    const bool hitY = (y > WORLD_H - RADIUS && vy > 0.f) || (y < RADIUS && vy < 0.f);

    posX[i] = std::clamp(x, RADIUS, WORLD_W - RADIUS);
    posY[i] = std::clamp(y, RADIUS, WORLD_H - RADIUS);
    velX[i] = hitX ? bounced(vx, e) : vx;
    velY[i] = hitY ? bounced(vy, e) : vy;
  }
}

export inline void resolveWalls(World &w) {
  // cause i need __restrict to prove to the compiler that there are no pointer aliasing.
  resolveWallsSoA(w.size(), w.posX.data(), w.posY.data(), w.velX.data(), w.velY.data(), w.restitution.data());
}

// one row of the pair matrix: body i vs every body after it
inline void collideRow(std::size_t i, std::size_t jBegin, std::size_t jEnd, float *__restrict posX,
                       float *__restrict posY, float *__restrict velX, float *__restrict velY,
                       const float *__restrict invMass, const float *__restrict restitution) {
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

  for (std::size_t j = jBegin; j < jEnd; ++j) {
    const float im2 = invMass[j];

    const float dx = px - posX[j];
    const float dy = py - posY[j];
    // distance^2 to compare weather there is a collision at all
    const float distSq = dx * dx + dy * dy;
    const float invMassSum = im1 + im2;

    // literally a bool for colliding and movable
    //* (sum checks for at least one movable)
    const float hit = (distSq < minDist * minDist && invMassSum > 0.f) ? 1.f : 0.f;

    const float dist = std::sqrt(distSq);

    //! clamped to not screw up calculations
    const float safeDist = std::max(dist, 1e-6f);
    const float safeSum = std::max(invMassSum, 1e-6f);

    //! concentric circles have no direction (dx,dy = 0,0) and identical gravity
    //! so they'd never separate. fall back to pushing straight up (-1,-1) in
    //! order to seperate
    const bool concentric = dist <= 1e-6f;
    const float nx = concentric ? -1.f : dx / safeDist;
    const float ny = concentric ? -1.f : dy / safeDist;

    //* multiplying by "hit" zeroes everything below for pairs that arent
    // touching or immobile pairs
    const float overlap = std::max((minDist - dist - deformity), 0.f) * 0.8f * hit;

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
  // must clamp otherwise sometimes velocity hits >1e22
  velX[i] = std::clamp(vx + dVx, -1000.f, 1000.f);
  velY[i] = std::clamp(vy + dVy, -1000.f, 1000.f);
}

// // O(n^2) archive version, kept for performance comparisons.
// export inline void solveCollisionsBrute(World &w) {
//   const std::size_t n = w.size();
//   for (std::size_t i = 0; i < n; ++i) {
//     collideRow(i, i + 1, n, w.posX.data(), w.posY.data(), w.velX.data(), w.velY.data(), w.invMass.data(),
//                w.restitution.data());
//   }
// }

// Requires scatterSorted to have ran this frame, which it shouldve
export inline void solveCollisions(World &w) {
  constexpr std::size_t cols = grid_cols;
  constexpr std::size_t rows = grid_rows;

  const std::uint32_t *cs = w.cellStart.data();

  float *posX = w.posX.data(), *posY = w.posY.data();
  float *velX = w.velX.data(), *velY = w.velY.data();
  const float *invMass = w.invMass.data(), *restitution = w.restitution.data();

  const std::uint32_t *cellOf = w.cellOf.data();
  const std::size_t n = w.size();

  for (std::size_t i = 0; i < n; ++i) {
    const std::size_t a = cellOf[i];
    const std::size_t cx = a % cols;
    const std::size_t cy = a / cols;
    const bool hasLeft = cx > 0;
    const bool hasRight = cx + 1 < cols;
    const bool hasBelow = cy + 1 < rows; // actually above now

    const std::size_t sameRowEnd = cs[hasRight ? a + 2 : a + 1];
    collideRow(i, i + 1, sameRowEnd, posX, posY, velX, velY, invMass, restitution);

    if (hasBelow) {
      const std::size_t b = a + cols;
      collideRow(i, cs[hasLeft ? b - 1 : b], cs[hasRight ? b + 2 : b + 1], posX, posY, velX, velY, invMass,
                 restitution);
    }
  }
}

inline void computeCellsSoA(std::size_t n, const float *__restrict posX, const float *__restrict posY,
                            std::uint32_t *__restrict cellOf) {
  // to auto truncate stuff and clamp to > 0;
  constexpr int cols = static_cast<int>(grid_cols);
  constexpr int rows = static_cast<int>(grid_rows);
  constexpr float invCell = 1.f / static_cast<float>(cell_size);

  for (std::size_t i = 0; i < n; i++) {
    const int cx = std::clamp(static_cast<int>(posX[i] * invCell), 0, cols - 1);
    // bottom up causes less jitter
    const int cy = rows - 1 - std::clamp(static_cast<int>(posY[i] * invCell), 0, rows - 1);

    cellOf[i] = static_cast<std::uint32_t>(cy * cols + cx);
  }
}

export inline void computeCells(World &w) {
  w.cellOf.resize(w.size());
  computeCellsSoA(w.size(), w.posX.data(), w.posY.data(), w.cellOf.data());
}

export inline void buildCellStart(World &w) {
  std::ranges::fill(w.cellStart, 0);

  // count amounts in each cell
  for (std::size_t i = 0; i < w.size(); i++) {
    w.cellStart[w.cellOf[i] + 1]++;
  }
  // sum those counts to get indices
  for (std::size_t c = 1; c <= gridCount; c++) {
    w.cellStart[c] += w.cellStart[c - 1];
  }
}

// first time using templates, should be correct, intended to handle float and uint8_t
template <typename T>
inline void permute(std::vector<T> &src, std::vector<T> &tmp, const std::uint32_t *__restrict dst, std::size_t n) {
  tmp.resize(n);
  // swaps i to its sorted slot.
  for (std::size_t i = 0; i < n; i++) {
    tmp[dst[i]] = src[i];
  }
  std::swap(src, tmp);
}

export inline void scatterSorted(World &w) {
  const std::size_t n = w.size();

  w.dst.resize(n);
  std::ranges::copy(w.cellStart, w.cursor.begin());
  for (std::size_t i = 0; i < n; i++) {
    w.dst[i] = w.cursor[w.cellOf[i]]++;
  }

  const std::uint32_t *d = w.dst.data();

  // move every attribute along with the object ID
  permute(w.posX, w.tmpF, d, n);
  permute(w.posY, w.tmpF, d, n);
  permute(w.invMass, w.tmpF, d, n);
  permute(w.velX, w.tmpF, d, n);
  permute(w.velY, w.tmpF, d, n);
  permute(w.forceX, w.tmpF, d, n);
  permute(w.forceY, w.tmpF, d, n);
  permute(w.restitution, w.tmpF, d, n);
  // permute(w.colorIdx, w.tmpU8, d, n);
  permute(w.cellOf, w.tmpU32, d, n);
}
