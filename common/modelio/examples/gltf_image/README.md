# Embedded GLB image bytes

[Русский](README.ru.md) · [Reference](../../doc/modelio_gltf_view_image.md)

Run from the ModelIO directory using CMake 3.10 or later.

```sh
mkdir -p build && cd build
cmake ..
cmake --build . --target modelio_gltf_image_example
./modelio_gltf_image_example
```

Expected output is `encoded bytes=4: demo`. The source generates a GLB from JSON and a four-byte textual placeholder for encoded image data. Decode texture metadata, locate image 0, consume only its declared bytes, then free the original container. Use an actual separately decoded PNG/JPEG when rendering.
