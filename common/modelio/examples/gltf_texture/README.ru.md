# Метаданные текстур и sampler GLB

[English](README.md) · [C99](main.c) · [Метаданные текстур и sampler GLB](../../doc/modelio_gltf_decode_texture.ru.md)

Индексы изображения и sampler, точные фильтры и повтор U/V, без загрузки ресурсов.

```sh
mkdir -p build-modelio
cd build-modelio
cmake ../common/modelio
cmake --build . --target modelio_gltf_texture_example
ctest -V -R '^modelio_gltf_texture_example$'
```
