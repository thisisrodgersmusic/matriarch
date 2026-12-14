base=/workspace/.matriarch-tools
export PYTHONPATH="$base/packages" PATH="$base/packages/bin:$base/sys/usr/bin:$PATH" CMAKE_BUILD_PARALLEL_LEVEL=4
export CPATH="$base/sys/usr/include:$base/sys/usr/include/freetype2" LIBRARY_PATH="$base/sys/usr/lib/x86_64-linux-gnu"
export PKG_CONFIG_PATH="$LIBRARY_PATH/pkgconfig:$base/sys/usr/share/pkgconfig" XDG_CACHE_HOME="$base/cache"
