#!/bin/bash
set -euo pipefail
src="${1:-build/Matriarch_artefacts/Release}"
root=$(mktemp -d)
plugins="$root/Library/Audio/Plug-Ins"
mkdir -p "$plugins/Components" "$plugins/VST3" "$root/Applications"
for bundle in "AU/Matriarch Lab.component" "VST3/Matriarch Lab.vst3" "Standalone/Matriarch Lab.app"; do
  lipo -verify_arch arm64 x86_64 "$src/$bundle/Contents/MacOS/Matriarch Lab"
done
ditto "$src/AU/Matriarch Lab.component" "$plugins/Components/Matriarch Lab.component"
ditto "$src/VST3/Matriarch Lab.vst3" "$plugins/VST3/Matriarch Lab.vst3"
ditto "$src/Standalone/Matriarch Lab.app" "$root/Applications/Matriarch Lab.app"
pkgbuild --root "$root" --identifier music.rodgers.matriarch.lab --version 0.1.0 Matriarch-Lab-unsigned.pkg
