# ModelIO — shared model exchange

[Русский](README.ru.md) · [Architecture and format roadmap](doc/ARCHITECTURE.md) · [Global help](../../docs/GLOBAL_HELP.md)

ModelIO is a portable C library for reading and writing 3D geometry. It does
not create a window, graphics context, shader or GPU buffer. A model may be
decoded once by a host, displayed through FlashVM, DisVM or Clutter3D, edited
on the CPU and exported independently of its renderer. Hosts supply bytes from
their own filesystem, network or virtual-resource services; the codec itself
does not open files or URLs.

The first implementation, in FlashVM v0.2694, supports **STL**: one ASCII solid or an exact binary
STL record sequence, encoding and decoding in both directions. The in-memory
triangle representation retains coordinates, winding and normals without
implicit unit conversion. STL does not convey a complete scene or a CAD solid.
The [architecture](doc/ARCHITECTURE.md) separates planned scene and precise CAD
models from this first mesh codec. [OBJ polygon read/write](doc/OBJ.md) now supports independent indices,
relative addressing and face-related material/group metadata. MTL resolution,
triangulation, glTF, GLB and ModelIO STEP remain open. [Vendored STEPcode](../../external/stepcode/README.md) now reads and writes four STEP schema profiles in trusted native-file tests; a controlled ModelIO C ABI and geometry/scene conversion are still open. No ActionScript binding or interactive viewer is claimed.

## Build and exercise

CMake 3.10, a C99 compiler and its standard math library suffice; no C++
compiler, GPU, external downloads or installed model importer is required.

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio
(cd build/modelio && ctest --output-on-failure)
```

These commands start from the repository root. In the FlashVM component
configuration, add `-DFVM_BUILD_MODELIO=ON` (default OFF); build
`modelio_stl_test` in the same build tree and run
`bundled/modelio/modelio_stl_test`. The library is not linked into the VM
or DisVM yet. For a library-only build set `MODELIO_BUILD_TESTS=OFF`.

The regression exercises ASCII/binary read/write, independent hand-specified
wire bytes, binary headers beginning with `solid`, float extremes, signed zeros,
empty models, malformed numbers, truncated or extra binary data, nonzero
vendor attributes, nonfinite values, limits and failure-atomic outputs.
Validated on Linux x64 with GCC 14.2 and CMake 3.10.3. Other platforms and
actual visualization remain to be tested. ASan/UBSan passed; LeakSanitizer
could not run under tracing in this environment, so leak detection was not exercised.

## API and ownership

Include [modelio/stl.h](include/modelio/stl.h) and link the `modelio` target.
The declarations are C89/C++98 callable; the implementation is C99.

- [modelio_stl_decode](doc/modelio_stl_decode.md): bounded read from memory.
- [modelio_stl_encode](doc/modelio_stl_encode.md): bounded export to memory.
- [modelio_stl_free](doc/modelio_stl_free.md): release allocated results.

A synchronous caller supplies stable input and its actual accessible length.
Set the per-call triangle/output limit according to the host's sandbox
budget. Do not retain large results merely because the parse succeeded. No
global model state, graphics handle or filesystem permission is involved.
The library does not check watertightness, repair meshes, preserve opaque STL
names/headers or support vendor binary color fields; nonzero facet attributes
are rejected rather than silently discarded.

[OBJ C API](doc/OBJ.md) · [OBJ tutorial](examples/obj_roundtrip/README.md).
