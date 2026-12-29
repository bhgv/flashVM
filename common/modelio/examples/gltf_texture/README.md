# GLB texture and sampler metadata

[Русский](README.ru.md) · [C99](main.c) · [GLB texture and sampler metadata](../../doc/modelio_gltf_decode_texture.md)

Image and sampler indices, exact filters and U/V wrapping, without resource loading.

```sh
mkdir -p build-modelio
cd build-modelio
cmake ../common/modelio
cmake --build . --target modelio_gltf_texture_example
ctest -V -R '^modelio_gltf_texture_example$'
```
