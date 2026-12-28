# Декодирование текстуры ATF на CPU

[English](README.md) · [Формат ATF](../../../doc/GRAPHICS_ATF.ru.md) · [Исходник](main.c)

В исходнике шесть оригинальных примеров: красный DXT1, непрозрачный зелёный ETC1, двойной ETC1 с зелёным цветом и альфой 70 и PVRTC1 с прямой альфой, raw v3 красный с дополнительным диапазоном ETC2 и raw v3 красный ETC2/EAC с альфой 137. Декодируем собственное неизменяемое изображение до создания устройства,
копируем метаданные, создаём точную CPU-текстуру, атомарно загружаем
все mip без scratch, проверяем все пиксели, независимо освобождаем устройство и изображение. Без GPU и установленного ATF-конвертера.

Из корня репозитория, GCC и стандартная математическая библиотека:

```sh
gcc -std=c90 -IflashVM/include flashVM/examples/embedding/graphics_atf/main.c \
    flashVM/src/capi/graphics*.c flashVM/src/capi/agal*.c -lm -o /tmp/fvm-atf
/tmp/fvm-atf
```

Ожидается `ATF first pixel: 255 0 0 255`, затем `ATF first pixel: 2 255 2 255`, затем `ATF first pixel: 2 255 2 70` затем `ATF first pixel: 255 189 181 102` затем `ATF first pixel: 255 0 0 255` и `ATF first pixel: 255 2 2 137`. CMake также обнаруживает примеры
embedding при их включении. Без сжатого GPU-хранилища и async upload.

- [Decode](../../../doc/FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md) заимствует вход на время вызова, передаёт собственное изображение с точным лимитом.
- [Info](../../../doc/FVM_GRAPHICS_ATF_IMAGE_INFO.ru.md) копирует метаданные без передачи владения.
- [Texture create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.ru.md) создаёт собственную текстуру устройства.
- [Upload image](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md) заимствует изображение у владельца устройства; полная цепочка без scratch.
- [Destroy image](../../../doc/FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) освобождает независимое изображение или NULL.
- [Прямой upload](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.ru.md) — альтернативный одновременный decode и публикация.
- [Read](../../../doc/FVM_GRAPHICS_TEXTURE_READ.ru.md) копирует пиксели в память вызывающего.
- [Жизнь устройства](../../../doc/GRAPHICS_DEVICE.ru.md) освобождает все собственные ресурсы.

Для простоты пример последовательный. Decode можно выполнить в рабочем потоке
со стабильным входом, затем хост синхронизирует передачу владельцу.
[Нативные тесты](../../../tests/graphics_atf_image_fixture.inc) используют POSIX потоки. Не реализована гостевая async-очередь и фоновая передача на GPU.
