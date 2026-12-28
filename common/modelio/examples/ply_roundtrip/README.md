# PLY roundtrip

[Русский](README.ru.md) · [PLY format subset](../../doc/PLY.md) · [Source](main.c)

Decode an original colored triangle, encode binary big-endian, decode again
and check the color, winding indices, independent vertex and corner UV. The face retains a nonnormalized normal (0,0,2) and independent RGBA 90 80 70 60; neither replaces vertex colors. The independent directed edge 2 → 0 retains RGBA 12 34 56 255. Expected U on vertex 1: 1; U on corner 1: 2. Rebuild clients with the new PLY structs. No files or graphics context.

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_ply_example
(cd build/modelio && ctest -R modelio_ply_example --output-on-failure)
```

API: [decode](../../doc/modelio_ply_decode.md), [encode](../../doc/modelio_ply_encode.md),
[free mesh](../../doc/modelio_ply_free.md), [free bytes](../../doc/modelio_ply_free_bytes.md).
The budget argument independently bounds mesh and encoded bytes. The encoding
argument selects ASCII, LE or BE. The example uses BE; all three are tested.
