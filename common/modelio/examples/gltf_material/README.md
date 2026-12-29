# GLB material metadata example

[Русский](README.ru.md) · [C99 source](main.c) · [Material API](../../doc/modelio_gltf_decode_material.md)

The source encodes its original JSON-only GLB, extracts a core PBR material
and prints its factors. No binary input, image, window or GPU is necessary.

From the repository root, using CMake 3.10:

```sh
mkdir -p build-modelio
cd build-modelio
cmake ../common/modelio
cmake --build . --target modelio_gltf_material_example
ctest -V -R '^modelio_gltf_material_example$'
```

A renderer would additionally select UV sets, load textures through the host,
and apply the metallic-roughness shading and alpha policy. No such renderer
is created by this tutorial.
