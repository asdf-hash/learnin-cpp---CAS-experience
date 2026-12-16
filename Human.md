# its like claude md but for people
### Main goal:
- make a 2d physics engine with balls.
- leverage SIMD (avx2 specifically)
- be fast, not deterministic— -ffastmath already gets rid of all hopes of deterministic simulations

### main.cpp: 
- handles raylib 
- calls engine stuff using accumulator

### engine.cppm:
- honestly borderline useless

### rigidBody.cppm:
- where the data structure is defined, Ie the SoA
  - the SoA consists of vectors for each attribute of a rigid body.
- many inline functions for organization purposes. must be inline for simd