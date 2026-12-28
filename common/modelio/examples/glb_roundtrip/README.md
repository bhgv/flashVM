# GLB in-memory round trip

[Русский](README.ru.md) · [ModelIO](../../README.md) · [GLB contract](../../doc/GLB.md) · [Source](main.c)

Build standalone from repository root:

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_glb_example
./build/modelio/modelio_glb_example
```

The example authors a minimal original asset JSON with a three-byte buffer, encodes it with a 1024-byte cap, verifies memory ranges and payloads, then frees the result. The fourth BIN byte is zero padding. No file generation, scene import or GPU required.

APIs: [modelio_glb_encode](../../doc/modelio_glb_encode.md) (JSON, optional BIN, output cap and owned result); [modelio_glb_probe](../../doc/modelio_glb_probe.md) (complete bytes and borrowed spans); [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.md) (release owned buffer).
