# Индексированный AGAL-треугольник на C90

[English](README.md) · [Архитектура](../../../doc/GRAPHICS_DRAW.ru.md) · [Исходник](main.c)

Программа создаёт свой треугольник и два шейдера из одной команды MOV в памяти,
без SWF, готовых шейдеров, GPU, окна ОС или зависимости от платформенной графики.
Используются те же C API устройства, AGAL и геометрии, что у привязок AVM2.

Из корня репозитория с CMake 3.10 и обычным минимальным профилем:

```sh
ROOT="$PWD"
mkdir -p build/graphics-draw
cd build/graphics-draw
cmake "$ROOT/flashVM" -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_graphics_draw_main
./flashvm_examples_embedding_graphics_draw_main
```

Ожидается: `triangle RGBA: 255 64 0 255`. Окрашен только пиксель (0,0);
остальные три прозрачны (правило top-left).

1. Собрать пару AGAL из wire-полей: `mov op,va0` и `mov oc,fc0`.
   Позиции — явные LE binary32 xyzw; индексы — LE uint16.
2. [Создать CPU](../../../doc/FVM_GRAPHICS_DEVICE_CREATE_CPU.ru.md),
   [настроить](../../../doc/FVM_GRAPHICS_DEVICE_CONFIGURE.ru.md) две поверхности 2x2,
   [очистить](../../../doc/FVM_GRAPHICS_DEVICE_CLEAR.ru.md) back.
3. [Создать типизированную](../../../doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) геометрию
   и [загрузить](../../../doc/FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) целые элементы.
   [Связать](../../../doc/FVM_GRAPHICS_VERTEX_BIND.ru.md) четыре слова с va0.
4. [Создать](../../../doc/FVM_GRAPHICS_PROGRAM_CREATE.ru.md), [загрузить](../../../doc/FVM_GRAPHICS_PROGRAM_UPLOAD.ru.md)
   и [выбрать](../../../doc/FVM_GRAPHICS_PROGRAM_BIND.ru.md) программу.
   [Константы](../../../doc/FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md) копируют один fc0.
5. [Нарисовать](../../../doc/FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.ru.md) один индексированный треугольник.
   Поток владельца синхронно отсекает, растеризует, вычисляет фрагментную
   программу и атомарно заменяет back. Front не меняется.
6. [Present](../../../doc/FVM_GRAPHICS_DEVICE_PRESENT.ru.md) публикует back во front;
   [readback](../../../doc/FVM_GRAPHICS_DEVICE_READBACK.ru.md) копирует четыре RGBA8 пикселя.
   Сравнить точный эталон, затем [удалить](../../../doc/FVM_GRAPHICS_DEVICE_DESTROY.ru.md)
   устройство на любом выходе. Токены истекают; при отказе ненулевой статус.

[Нативная пиксельная регрессия](../../../tests/graphics_draw.c) проверяет общие
рёбра, отсечение, перспективу varying, scissor, culling, смешивание, discard
и откат неверного второго треугольника. Depth/stencil и выборка реализованы в эталонном пути; GPU, автоматический LOD и композиция Stage открыты.

Во втором рисовании команда фрагмента меняется на tex oc,fc0,fs0. [Создаётся](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.ru.md) текстура 1x1, [загружается](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD.ru.md) RGBA8, [привязывается](../../../doc/FVM_GRAPHICS_TEXTURE_BIND.ru.md) fs0, атомарно заменяется выбранная программа и выполняется рисование. Точный результат: `textured triangle RGBA: 23 69 103 255`. Текстура, геометрия и программа удаляются вместе с устройством. [AGAL tex](../../../doc/GRAPHICS_AGAL_TEXTURE.ru.md).

Третий проход: [рисовать в новую текстуру](../../../doc/FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE.ru.md), [читать](../../../doc/FVM_GRAPHICS_TEXTURE_READ.ru.md) точные пиксели, привязать как fs0 и нарисовать в backbuffer. Ожидается `RTT second pass RGBA: 23 69 103 255`. Без GPU и постоянной цели.

Дополнительный [проход D24S8](../../../doc/FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE_DEPTH.ru.md) начинает с depth 1, включает LESS и запись глубины, привязывает исходную текстуру без обратной связи, рисует в прежнюю offscreen-цель. Для z/w=0.5 первый упакованный пиксель D24S8: `RTT D24S8: 0 0 128 0`. Эти 16 байт принадлежат вызывающему; проход не выполняет present.

Следующий проход: [выбрать цель](../../../doc/FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.ru.md), очистить её, включить LESS и depth write, вызвать обычный draw, прочитать D24S8 и [вернуться в back](../../../doc/FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.ru.md). Временная поверхность удаляется без изменения back; ожидается `RTT scoped attachment: PASS`.

Перед возвратом в back [копируем активную поверхность](../../../doc/FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.ru.md) в 16 байт вызывающего (2×2 RGBA8, stride 8); сравниваем все пиксели, без present. Результат `RTT active color snapshot: PASS`. Можно передать копию 2D-компоненту хоста независимо от владельца текстуры.
