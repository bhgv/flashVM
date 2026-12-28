# Декодирование текстуры ATF на CPU

[English](README.md) · [Формат ATF](../../../doc/GRAPHICS_ATF.ru.md) · [Исходник](main.c)

В исходнике шесть оригинальных примеров: красный DXT1, непрозрачный зелёный ETC1, двойной ETC1 с зелёным цветом и альфой 70 и PVRTC1 с прямой альфой raw v3 красный с дополнительным диапазоном ETC2 и raw v3 красный ETC2/EAC с альфой 137. Проверяем данные,
создаём точную CPU-текстуру, атомарно загружаем все mip, читаем первый
пиксель и освобождаем устройство. Без GPU и установленного ATF-конвертера.

Из корня репозитория, GCC и стандартная математическая библиотека:

```sh
gcc -std=c90 -IflashVM/include flashVM/examples/embedding/graphics_atf/main.c \
    flashVM/src/capi/graphics*.c flashVM/src/capi/agal*.c -lm -o /tmp/fvm-atf
/tmp/fvm-atf
```

Ожидается `ATF first pixel: 255 0 0 255`, затем `ATF first pixel: 2 255 2 255`, затем `ATF first pixel: 2 255 2 70` затем `ATF first pixel: 255 189 181 102` затем `ATF first pixel: 255 0 0 255` и `ATF first pixel: 255 2 2 137`. CMake также обнаруживает примеры
embedding при их включении. Без сжатого GPU-хранилища и async upload.

- [Probe](../../../doc/FVM_GRAPHICS_ATF_PROBE.ru.md) заимствует вход, проверяет префикс.
- [Texture create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.ru.md) создаёт собственную текстуру устройства.
- [ATF upload](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.ru.md) заимствует вход, ограничивает scratch и публикует атомарно.
- [Read](../../../doc/FVM_GRAPHICS_TEXTURE_READ.ru.md) копирует пиксели в память вызывающего.
- [Жизнь устройства](../../../doc/GRAPHICS_DEVICE.ru.md) освобождает все собственные ресурсы.
