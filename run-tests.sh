#!/usr/bin/env bash
# Compila y corre la suite de la Practica 4.
#   ./run-tests.sh
# Sale con 0 solo si la mejora obligatoria pasa y hay al menos una electiva.
set -e
JUCE_DIR="${JUCE_DIR:-/Applications/JUCE-8.0.16-security}"
cmake -S . -B build -DJUCE_DIR="$JUCE_DIR" > /dev/null
cmake --build build --config Release --target TestsPlugin4 -j 8 > /dev/null
exec "$(dirname "$0")/build/TestsPlugin4_artefacts/Release/TestsPlugin4"
