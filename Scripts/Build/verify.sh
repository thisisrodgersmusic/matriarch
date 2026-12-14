#!/usr/bin/env bash
set -euo pipefail
source Scripts/Build/activate.sh
cmake -S . -B build-cloud -G Ninja -DFETCHCONTENT_SOURCE_DIR_JUCE="$base/JUCE" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"
cmake --build build-cloud
ctest --test-dir build-cloud --output-on-failure
