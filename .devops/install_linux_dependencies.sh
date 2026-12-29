#!/usr/bin/env bash
set -euo pipefail

if [[ "${RUNNER_OS:-Linux}" != "Linux" ]]; then
    echo "This script installs Linux build dependencies only."
    exit 0
fi

if ((EUID == 0)); then
    apt=(apt-get)
else
    apt=(sudo apt-get)
fi

"${apt[@]}" update
"${apt[@]}" install -y --no-install-recommends \
    libfreetype-dev \
    libharfbuzz-dev \
    libx11-dev \
    libudev-dev \
    libxcb1-dev \
    libxcb-image0-dev \
    libxcb-randr0-dev \
    libxcb-util0-dev \
    libxcb-icccm4-dev \
    libxcb-xkb-dev \
    libxcb-keysyms1-dev \
    libxcb-xinerama0-dev \
    libxcursor-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxi-dev \
    libgl1-mesa-dev \
    libjpeg-dev
