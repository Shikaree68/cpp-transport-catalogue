#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build"

cmake -S "$ROOT" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=ON
cmake --build "$BUILD"

printf '\nBackend: %s\nGUI:     %s\n' \
	"$BUILD/bin/transport_catalogue.exe" \
	"$BUILD/bin/transport_catalogue_gui.exe"
