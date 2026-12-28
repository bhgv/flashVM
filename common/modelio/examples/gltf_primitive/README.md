# Extract one embedded glTF triangle

[Русский](README.ru.md) · [ModelIO](../../README.md) · [glTF contract](../../doc/GLTF.md) · [Source](main.c)

Build standalone from the repository root (C99 and CMake 3.10):

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_gltf_example
./build/modelio/modelio_gltf_example
```

The example authors three XYZ positions as original little-endian binary32 bytes, writes GLB using a 4096-byte wire cap, extracts mesh 0/primitive 0 with a 65536-byte live allocation cap, frees GLB and prints three vertices, one triangle and generated indices 0,1,2. Finally free the owned mesh. No external files, GPU or scene evaluated.

APIs: [modelio_glb_encode](../../doc/modelio_glb_encode.md), [modelio_gltf_decode_primitive](../../doc/modelio_gltf_decode_primitive.md), [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.md), [modelio_gltf_free](../../doc/modelio_gltf_free.md).
