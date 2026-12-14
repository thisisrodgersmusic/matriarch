#!/bin/bash
set -euo pipefail
src="${1:-build/Matriarch_artefacts/Release}"
root=$(mktemp -d)
plugins="$root/Library/Audio/Plug-Ins"
mkdir -p "$plugins/Components" "$plugins/VST3" "$root/Applications"
for bundle in "AU/Matriarch Lab.component" "VST3/Matriarch Lab.vst3" "Standalone/Matriarch Lab.app"; do
  lipo "$src/$bundle/Contents/MacOS/Matriarch Lab" -verify_arch arm64 x86_64
done
ditto "$src/AU/Matriarch Lab.component" "$plugins/Components/Matriarch Lab.component"
ditto "$src/VST3/Matriarch Lab.vst3" "$plugins/VST3/Matriarch Lab.vst3"
ditto "$src/Standalone/Matriarch Lab.app" "$root/Applications/Matriarch Lab.app"
pkgbuild --root "$root" --identifier music.rodgers.matriarch.lab --version 0.2.1 Matriarch-Lab-unsigned.pkg
pkgutil --payload-files Matriarch-Lab-unsigned.pkg > "$root/payload.txt"
for path in "Library/Audio/Plug-Ins/Components/Matriarch Lab.component" "Library/Audio/Plug-Ins/VST3/Matriarch Lab.vst3" "Applications/Matriarch Lab.app"; do
  grep -F "$path/Contents/MacOS/Matriarch Lab" "$root/payload.txt"
done
shasum -a 256 Matriarch-Lab-unsigned.pkg
