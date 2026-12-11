#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build"
DIST="$ROOT/dist"
GUI="$BUILD/bin/transport_catalogue_gui.exe"
BACKEND="$BUILD/bin/transport_catalogue.exe"

if [[ ! -f "$GUI" || ! -f "$BACKEND" ]]; then
	echo "Сначала соберите проект: ./scripts/build_gui_msys2.sh" >&2
	exit 1
fi

rm -rf "$DIST"
mkdir -p "$DIST"
cp "$GUI" "$BACKEND" "$DIST/"

if command -v windeployqt6 >/dev/null 2>&1; then
	windeployqt6 --release --no-translations "$DIST/transport_catalogue_gui.exe"
elif command -v windeployqt >/dev/null 2>&1; then
	windeployqt --release --no-translations "$DIST/transport_catalogue_gui.exe"
else
	echo "windeployqt не найден: Qt DLL не скопированы." >&2
fi

# Копируем зависимости backend и Qt, которые нашлись в /mingw64.
for exe in "$DIST"/*.exe; do
	while IFS= read -r dll; do
		[[ -f "$dll" ]] && cp -n "$dll" "$DIST/"
	done < <(ldd "$exe" | awk '$3 ~ /^\/mingw64\// { print $3 }')
done

printf 'Готово: %s\n' "$DIST"
