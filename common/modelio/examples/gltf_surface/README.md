# Read a GLB triangle with its base color map

[Русский](README.ru.md) · [Source](main.c) · [Surface API](../../doc/modelio_gltf_decode_surface.md) · [GLB](../../doc/GLTF.md)

A C99 compiler and CMake 3.10 or later are sufficient. Start in the ModelIO
directory. Tests and executable examples are enabled by default.

```sh
mkdir -p build && cd build
cmake ..
cmake --build . --target modelio_gltf_surface_example
./modelio_gltf_surface_example
```

The expected line is `vertices=3 baseColor=demo`.

1. The JSON in main.c describes three positions, three UV pairs and four
   image bytes in consecutive views. The primitive selects material 0, whose
   base color map points to texture 0 and then image 0.
2. The zero-filled BIN starts every component at zero. Four set_one calls
   set the X and Y unit edges and their matching U and V components. The last
   four bytes hold the text demo, a placeholder for transporting encoded bytes.
3. [modelio_glb_encode](../../doc/modelio_glb_encode.md) combines metadata and
   BIN. Its output owns the GLB. A failed encode returns before any cleanup.
4. [modelio_gltf_decode_surface](../../doc/modelio_gltf_decode_surface.md)
   selects mesh 0 and primitive 0 under a separate 64 KiB allocation budget.
   If a link fails, only the GLB needs cleanup.
5. The program prints the vertex count and writes exactly four borrowed bytes.
   The PNG MIME label here demonstrates selection alone. Rendering requires
   an actual encoded image and a separate pixel decoder.
6. [modelio_gltf_free](../../doc/modelio_gltf_free.md) releases the mesh.
   [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.md) then releases
   the GLB and invalidates the borrowed image.
