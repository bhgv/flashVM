# JSON-GLib for Clutter3D

[Русский](README.ru.md) · [Clutter3D SDK](../clutter3d/README.md)

Both Linux Clutter3D profiles build the static JSON-GLib 1.6.6 library from the
unchanged [upstream sources](upstream/json-glib) bundled in this directory.
The recipe builds the C library and installs it with its headers,
`json-glib-1.0.pc` and `COPYING` into the private SDK prefix.
It uses CMake 3.10+, a C99 compiler, pkg-config, GLib/GIO 2.54+ development files
and the GLib tool `glib-mkenums`. The [upstream revision](PROVENANCE.json) and
[LGPL license](upstream/COPYING) accompany the sources.

To build the library separately, run these commands from this directory.

```sh
sdk="$PWD/build/sdk"
cmake -H. -Bbuild -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$sdk"
cmake --build build --target install
PKG_CONFIG_PATH="$sdk/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}" \
  pkg-config --modversion json-glib-1.0
```

The last command prints `1.6.6`. The Clutter3D build runs this step automatically.
