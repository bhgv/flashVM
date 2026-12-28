# Хранилище RGBA8 с mip/cube

[English](README.md) · [Договор](../../../doc/GRAPHICS_TEXTURE.ru.md) · [Исходник](main.c)

Пример C89 применяет headless CPU-провайдер и cube 2x2 с полной цепочкой
из двух уровней. Загружает mip 1x1 грани 5, печатает смещение. Выборка направления (0,0,-1) с явным LOD 1 и линейной фильтрацией текселей. GPU-объекты
не создаются, треугольники не рисуются.

Из корня компонента FlashVM, toolchain C89/C++98 и CMake:

```sh
mkdir -p build-texture
cd build-texture
cmake .. -DFVM_DEFS_FILE="$PWD/../cmake/profiles/minimal.defs" -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_graphics_textures_main
./flashvm_examples_embedding_graphics_textures_main
```

Ожидается: `6 faces, 2 levels, 120 bytes; last mip offset 116` и `sample RGBA8: 23 45 67 255`.
Пример создаёт устройство, выделяет текстуру, получает разметку и mip,
загружает один плотный пиксель R,G,B,A, освобождает текстуру и устройство.
Устройство удаляется также при отказе. Все методы выполняются владельцем.

API: [create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.ru.md),
[info](../../../doc/FVM_GRAPHICS_TEXTURE_INFO.ru.md),
[level](../../../doc/FVM_GRAPHICS_TEXTURE_LEVEL.ru.md),
[upload](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD.ru.md),
[dispose](../../../doc/FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md), [инициализация](../../../doc/FVM_GRAPHICS_SAMPLER_INIT.ru.md), [выборка куба](../../../doc/FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.ru.md).
