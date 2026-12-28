# Extract a static scene hierarchy from GLB

[Русский](README.ru.md) · [ModelIO](../../README.md) · [Scene API](../../doc/modelio_gltf_decode_scene.md) · [Source](main.c)

Build standalone from the repository root with C99 and CMake 3.10:

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_gltf_scene_example
./build/modelio/modelio_gltf_scene_example
```

1. Author two nodes in JSON: parent translated by (2,0,0), child by (0,3,0). The scene contains parent 0 and declares scene 0 as default.
2. Encode GLB in memory with a 4096-byte output cap, no BIN because no vertex data is used.
3. Select the declared default with NO_INDEX and a 65536-byte allocation cap. The result owns the scene metadata, so free the original GLB immediately. Check status and handle any failure before reading nodes.
4. Iterate breadth-first; the world translation lives in columns at offsets 12, 13 and 14. Parent composition adds the translations here.
5. Release the scene; no file, GPU, external buffer or VM is needed.

Expected output:

```text
node 0: world translation 2.0 0.0 0.0
node 1: world translation 2.0 3.0 0.0
```

APIs: [modelio_glb_encode](../../doc/modelio_glb_encode.md), [modelio_gltf_decode_scene](../../doc/modelio_gltf_decode_scene.md), [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.md), [modelio_gltf_scene_free](../../doc/modelio_gltf_scene_free.md). For mesh geometry use [primitive extraction](../../doc/modelio_gltf_decode_primitive.md).
