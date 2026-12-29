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

[![video](https://img.youtube.com/vi/AnCReCPR28o/maxresdefault.jpg)](https://youtu.be/AnCReCPR28o)

## Building ##

Requires CMake and one of the following compilers:

* GCC 13 or newer
* Clang 17 or newer [Not Tested]
* Visual Studio 2019 or newer [Not Tested]

NBodySim requires the following dependencies:

* [SFML](http://sfml-dev.org) 3 or newer

Use CMake to build the project and install.

```bash
mkdir build && cd build
cmake -DSFML_ROOT=<sfml root> ..
make -j4
```
