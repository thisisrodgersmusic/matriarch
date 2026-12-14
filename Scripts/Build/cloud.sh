#!/usr/bin/env bash
# Debian 13 x86_64 Codex image, with runtime libraries already installed.
set -euo pipefail
base=/workspace/.matriarch-tools
mkdir -p "$base/apt/lists/partial"
cd "$base/apt"
echo 'deb https://deb.debian.org/debian trixie main' >list.list
apt_local() {
  apt-get -o Dir::State::lists="$PWD/lists" -o Dir::Etc::sourcelist="$PWD/list.list" -o Dir::Etc::sourceparts=- -o Dir::Cache="$PWD" "$@"
}
apt_local update
apt_local download libasound2-dev libbrotli-dev libbz2-dev libfontconfig-dev libfreetype-dev libgl-dev libglx-dev libice-dev libpng-dev libsm-dev libx11-dev libxau-dev libxcb1-dev libxcomposite-dev libxcursor-dev libxdmcp-dev libxext-dev libxfixes-dev libxinerama-dev libxrandr-dev libxrender-dev libxss-dev ngspice x11proto-dev
for deb in *.deb; do dpkg-deb -x "$deb" "$base/sys"; done
cd "$base/sys/usr/lib/x86_64-linux-gnu"
for link in *.so; do
  if [[ -L $link && ! -e $link ]]; then
    target=$(readlink "$link")
    if [[ "$target" != */* && -e /usr/lib/x86_64-linux-gnu/$target ]]; then
      ln -s "/usr/lib/x86_64-linux-gnu/$target" "$target"
    fi
  fi
done
cd "$base"
uv pip install --no-cache --target "$base/packages" cmake==3.31.6 ninja==1.13.2 clang-format==23.1.5
if [[ ! -d JUCE ]]; then
  git clone --depth 1 -b 8.0.6 https://github.com/juce-framework/JUCE.git JUCE
fi
test "$(git -C JUCE rev-parse HEAD)" = 51a8a6d7aeae7326956d747737ccf1575e61e209
