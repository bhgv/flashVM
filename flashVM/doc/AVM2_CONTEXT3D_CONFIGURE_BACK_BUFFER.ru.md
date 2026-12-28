# Context3D.configureBackBuffer (FP11.0 / SWF13)

[English](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) · [Stage3D](AVM2_STAGE3D.ru.md) ·
[Договор многовыборочной отрисовки](GRAPHICS_MULTISAMPLE.ru.md) ·
[Пример из исходников](../examples/actionscript/swf13_stage3d_multisample/README.ru.md)

```actionscript
context.configureBackBuffer(width:int, height:int, antiAlias:int,
                            enableDepthAndStencil:Boolean = true):void
```

| Аргумент | Эталонная реализация |
| --- | --- |
| width, height | Положительные размеры до 4096 пикселей, дополнительно ограниченные логическим бюджетом устройства 32 МиБ вместе с ресурсами. |
| antiAlias | 0 — обычная одна проба; 2, 4 или 8 — независимые пробы цвета, глубины и stencil. Другие значения вызывают Error, включая 1 и 16. |
| enableDepthAndStencil | True (по умолчанию) выделяет D24S8 на пробу, false — только цвет. |

Вызывать в потоке владельца живого Context3D. Успешная настройка заменяет
back и front, сбрасывает pipeline и завершает активную текстурную область.
Неверные размеры/пробы, нехватка памяти устройства и отказ лимита исполнения
не заменяют предыдущие поверхности. Для P пикселей и N проб учитываются
8P для разрешённых back/front, дополнительно 4PN для цветов при N > 1,
и 4PN при наличии depth/stencil. Clear до изменения учитывает разрешённый
цвет и все его пробы, либо байты выбранных вспомогательных проб.
Draw и resolve учитываются общим CPU-растеризатором.

Clear, drawTriangles, drawToBitmapData и present сохраняют прежний интерфейс
разрешённой RGBA8. Последовательные draw используют одни и те же отдельные
пробы; [render-to-texture](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) независимо допускает 0/2/4/8, а возврат
к backbuffer не снижает её число проб. Аппаратная MSAA и тождество
шаблона проб Adobe не заявляются.

Реализация: [гостевой адаптер](../src/avm2/stage3d_calls.cpp),
[fvm_graphics_device_configure_reference_multisample](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.ru.md),
[fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.ru.md),
[fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.ru.md).

Гостевой путь и runner проверены синтаксически как C++98; исполнение
SWF13 из исходников на интерпретаторе/JIT требует ASC и пока не выполнено.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:31](../include/flashvm/graphics_multisample.h#L31) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:59](../include/flashvm/graphics_multisample.h#L59) |
<!-- source-links:end -->
