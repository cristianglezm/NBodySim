# NBodySim - Agent Context

NBodySim is a C++20 SFML application that simulates gravitational interactions using a Barnes-Hut quadtree.

## Project structure

- `src/Particle.*`: particle state and gravitational helper functions.
- `src/BarnesHutTree.*`: quadtree insertion, mass distribution, force calculation, and debug rendering.
- `src/NbodySim.*`: simulation loop, input, and SFML rendering.
- `CMakeLists.txt`: CMake build and SFML dependency configuration.

## Development guidelines

- Keep changes focused and follow the existing C++ style and SFML 3 APIs.
- Preserve the simulation's interactive controls and rendering behavior unless a change explicitly targets them.
- Treat force-law, timestep, and Barnes-Hut opening-criterion changes as behavior changes; validate them with focused tests or a direct-force reference.
- Prefer reusing storage in the per-frame update path. Avoid creating threads or allocating temporary buffers every frame without benchmark evidence.
- Do not add dependencies without first checking whether the standard library or existing SFML facilities are sufficient.
- Keep comments rare; explain non-obvious reasoning rather than restating the code.
- Surface unrelated defects separately instead of expanding the scope of an optimization.
