# Типизированные буферы геометрии на C90

[English](README.md) · [ABI устройства](../../../doc/GRAPHICS_DEVICE.ru.md) · [API буферов](../../../doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md)

[main.c](main.c) описывает собственный треугольник из трёх двухкомпонентных
вершин и трёх индексов. Не нужны шейдер, GPU, вызов рисования или окно.
Пример показывает тракт данных, общий с будущими AS3 VertexBuffer3D
и IndexBuffer3D.

Из существующего каталога сборки FlashVM CMake 3.10 с включёнными примерами:

```sh
cmake --build . --target flashvm_examples_embedding_graphics_buffers_main
./flashvm_examples_embedding_graphics_buffers_main
```

Ожидается:

```text
vertex 3 x 2, 24 bytes
index 3, 6 bytes
disposed: 0 bytes
```

1. Координаты содержат ровно 6 компонент IEEE binary32 в little-endian:
   (-1,-1), (1,-1), (0,1). Индексы — плотные uint16 значения 0, 1, 2.
   Явные байты исключают предположение о порядке байтов float хоста.
2. Установить стандартный бюджет и создать CPU-провайдер.
3. [Создать типизированные буферы](../../../doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md)
   с неизменяемой разметкой элементов. Вершина занимает 8 байтов, индекс 2 байта.
4. [Загрузить](../../../doc/FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) полные
   диапазоны с элемента 0; точный объём и границы проверяются до callback
   провайдера. Устройство копирует данные синхронно.
5. [Info](../../../doc/FVM_GRAPHICS_BUFFER_INFO.ru.md) выдаёт разметку без
   дескриптора провайдера. Удалить оба ресурса и проверить нулевой логический
   объём. Устройство удаляется на любом выходе.

Независимый mock в [graphics_device.c](../../../tests/graphics_device.c)
и [тесте разметки](../../../tests/graphics_buffer_typed_fixture.inc) проверяет
точные копии байтов, откат при отказе провайдера, старые RAW-буферы, потерю
устройства и истёкшие токены. [Привязки AS3](../../../doc/AVM2_STAGE3D_BUFFERS.ru.md) используют этот API. Рисование остаётся отдельной работой.
