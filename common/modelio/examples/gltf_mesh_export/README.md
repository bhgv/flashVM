# Export an indexed triangle mesh to GLB 2.0

[Русский](README.ru.md) · [ModelIO](../../README.md) · [glTF contract](../../doc/GLTF.md) · [Source](main.c)

Build standalone from repository root (C99, CMake 3.10):

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_gltf_write_example
./build/modelio/modelio_gltf_write_example
```

The example authors three XYZ positions, unit normals, UVs and index triple. Export with a 4096-byte exact output cap; the writer emits a local scene with one node and one indexed primitive, using U8 indices. Decode primitive 0 with a 65536-byte allocation budget, release GLB and print counts. Release the owned decoded mesh; source arrays remain on the caller's stack. No filesystem, GPU, external assets or original model bundle.

APIs: [modelio_gltf_encode_mesh](../../doc/modelio_gltf_encode_mesh.md), [modelio_gltf_decode_primitive](../../doc/modelio_gltf_decode_primitive.md), [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.md), [modelio_gltf_free](../../doc/modelio_gltf_free.md).
