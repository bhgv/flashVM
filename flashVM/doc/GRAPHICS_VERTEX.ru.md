# Атрибуты вершин и эталонное выполнение (R16)

[English](GRAPHICS_VERTEX.md) · [Device](GRAPHICS_DEVICE.ru.md) · [AGAL](GRAPHICS_PROGRAM.ru.md) · [Tutorial](../examples/embedding/graphics_buffers/README.ru.md)

Общее устройство хранит восемь слабых привязок вершин независимо от провайдера.
Владелец один раз загружает типизированную геометрию, связывает смещения в словах,
может копировать компоненты в те же входные регистры вычислителя AGAL.
Необязательная таблица геометрии читает существующее хранилище провайдера;
полная теневая CPU-копия и изменение ABI v1 не нужны. При вызове связанной вершины
принятый план шейдера, а не угадывание вызывающего, определяет маску атрибутов.
CPU — эталонный провайдер; впоследствии renderer сможет использовать привязки прямо на GPU.

Пример загружает свой треугольник и читает вершину 2 по uint16-индексу.
Этот пример не рисует; отдельный цветовой API обходит индексы, отсекает и растеризует с необязательными depth/stencil и [выборкой](GRAPHICS_AGAL_TEXTURE.ru.md). AS3 setVertexBufferAt использует те же нативные слоты.
 Нативный порядок плотных байтов — явно заданный договор,
не подтверждённое поведение Adobe. Провайдер без расширения сохраняет привязки,
но не читает ненулевые данные; неявного CPU fallback нет.

## API

- [fvm_graphics_device_create_with_geometry](FVM_GRAPHICS_DEVICE_CREATE_WITH_GEOMETRY.ru.md)
- [fvm_graphics_buffer_read_elements](FVM_GRAPHICS_BUFFER_READ_ELEMENTS.ru.md)
- [fvm_graphics_vertex_bind](FVM_GRAPHICS_VERTEX_BIND.ru.md)
- [fvm_graphics_vertex_get_binding](FVM_GRAPHICS_VERTEX_GET_BINDING.ru.md)
- [fvm_graphics_vertex_read](FVM_GRAPHICS_VERTEX_READ.ru.md)
- [fvm_graphics_program_run_bound_vertex](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.ru.md)
[Привязка атрибутов AS3](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md) · [Context3DVertexBufferFormat](AVM2_CONTEXT3D_VERTEX_FORMAT.ru.md).

[Индексированное эталонное рисование](GRAPHICS_DRAW.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_read_elements` | function | [include/flashvm/graphics_vertex.h:54](../include/flashvm/graphics_vertex.h#L54) |
| `fvm_graphics_device_create_with_geometry` | function | [include/flashvm/graphics_vertex.h:40](../include/flashvm/graphics_vertex.h#L40) |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
| `fvm_graphics_vertex_bind` | function | [include/flashvm/graphics_vertex.h:88](../include/flashvm/graphics_vertex.h#L88) |
| `fvm_graphics_vertex_get_binding` | function | [include/flashvm/graphics_vertex.h:94](../include/flashvm/graphics_vertex.h#L94) |
| `fvm_graphics_vertex_read` | function | [include/flashvm/graphics_vertex.h:110](../include/flashvm/graphics_vertex.h#L110) |
<!-- source-links:end -->
