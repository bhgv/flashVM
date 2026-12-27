# Цепочки mip и грани куба в C90

[English](README.md) · [API](../../../doc/GRAPHICS_TEXTURE.ru.md) · [Устройство](../../../doc/GRAPHICS_DEVICE.ru.md)

[main.c](main.c) выделяет реальные нативные хранилища RGBA8 без окна, GPU или шейдера. Показаны разные размеры уровней и загрузка строки с отступом. Из каталога существующей сборки FlashVM (CMake 3.10, FVM_BUILD_EXAMPLES=ON):

```sh
cmake --build . --target flashvm_examples_embedding_graphics_textures_main
./flashvm_examples_embedding_graphics_textures_main
```

Ожидается:

```text
2D 3x2 levels=2 bytes=28
cube face=5 mip=1 offset=116 bytes=4
owned 148 bytes
disposed: 0 bytes
```

1. Создать CPU-устройство с обычным бюджетом. Настроенный цветовой буфер не нужен.
2. [Создать текстуры](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.ru.md): 3x2 + 1x1 = 28 байт; куб 2x2 + 1x1 = 20 байт на грань, всего 120.
3. [Загрузить](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_LEVEL.ru.md) две строки RGBA8 по 12 байт; stride равен 16, исходный объём 28. Четыре байта padding между строками пропускаются. Отдельно загрузить один пиксель грани 5, mip 1.
4. [Info](../../../doc/FVM_GRAPHICS_TEXTURE_INFO.ru.md) и [Level](../../../doc/FVM_GRAPHICS_TEXTURE_LEVEL.ru.md) возвращают только метаданные. Смещение последнего уровня 5*20+16=116 байт.
5. [Dispose](../../../doc/FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md) сразу освобождает обе цепочки. Info устройства показывает ноль; main всегда удаляет устройство.

Независимый [mock-тест](../../../tests/graphics_texture_fixture.inc) проверяет точные байты, отказы и потерю устройства. Нет семплирования, шейдеров, генерации mipmap и физического GPU.
