# NBodySim #

[![ci](https://github.com/cristianglezm/NBodySim/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/cristianglezm/NBodySim/actions/workflows/ci.yml) [![License](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)

N-Body Simulation using a Barnes Hut.

Keys:

* F -> Fast generation press left mouse button to add bodies.
* T -> To see the Barnes-Hut regions.
* B -> Toggle a fixed red body with a mass 100 times current mass.
* Left Shift -> Increases mass.
* Left Control -> Decreases mass.
* Arrow Keys -> Move the camera.
* \+ key -> Zoom in.
* \- key -> Zoom out.

The simulation uses pixel positions and a softened gravity model tuned for visualization, rather than SI units. Particle forces are computed from the same frame state before any positions are advanced.

Force calculations for larger particle sets use a bounded persistent worker pool. Particle rendering uses one streaming vertex buffer that grows geometrically and updates only the active vertex range.

[![video](https://img.youtube.com/vi/AnCReCPR28o/maxresdefault.jpg)](https://youtu.be/AnCReCPR28o)

## Building ##

Requires CMake and one of the following compilers:

* GCC 13 or newer
* Clang 17 or newer [Not Tested]
* Visual Studio 2019 or newer [Not Tested]

NBodySim requires the following dependencies:

* [SFML](http://sfml-dev.org) 3 or newer

Use CMake to configure and build. CMake uses an installed SFML 3 when available,
otherwise it fetches SFML 3.1.0 automatically. The build needs network access
when fetching SFML.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --install build
```
