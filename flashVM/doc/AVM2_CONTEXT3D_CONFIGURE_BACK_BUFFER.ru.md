# Context3D.configureBackBuffer (FP11.0 / SWF13)

**0.3060.** [Context3D.maxBackBufferWidth / maxBackBufferHeight](AVM2_CONTEXT3D_BUFFER_LIMITS.ru.md). Пределы по осям действуют с FP15 и принадлежат конкретному контексту.

[English](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) · [Stage3D](AVM2_STAGE3D.ru.md) ·
[Договор многовыборочной отрисовки](GRAPHICS_MULTISAMPLE.ru.md) ·
[Пример из исходников](../examples/actionscript/swf13_stage3d_multisample/README.ru.md)

```actionscript
context.configureBackBuffer(width:int, height:int, antiAlias:int,
                            enableDepthAndStencil:Boolean = true,
                            wantsBestResolution:Boolean = false,
                            wantsBestResolutionOnBrowserZoom:Boolean = false):void
```

| Аргумент | Эталонная реализация |
| --- | --- |
| width, height | Положительные размеры до 4096 пикселей, дополнительно ограниченные логическим бюджетом устройства 32 МиБ вместе с ресурсами. |
| antiAlias | 0 — обычная одна проба; 2, 4 или 8 — независимые пробы цвета, глубины и stencil. Другие значения вызывают Error, включая 1 и 16. |
| enableDepthAndStencil | True (по умолчанию) выделяет D24S8 на пробу, false — только цвет. |
| wantsBestResolution | FP11.4 / SWF17. Учитывать Stage.contentsScaleFactor. |
| wantsBestResolutionOnBrowserZoom | FP15 / SWF26. Следить за Stage.browserZoomFactor до следующей успешной настройки. |

Число аргументов до FP11.4 равно 3–4, затем до FP14 включительно 3–5, с FP15 допускается 3–6. С FP15 свойства только для чтения Context3D.backBufferWidth и backBufferHeight сообщают физические размеры в пикселях, изначально нулевые, в том числе при выбранной текстуре. Event.BROWSER_ZOOM_CHANGE содержит строку browserZoomChange. См. [fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.ru.md).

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

[AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#configureBackBuffer()) · [Stage](https://airsdk.dev/reference/actionscript/3.0/flash/display/Stage.html) · [SDK ABC](https://github.com/nexussays/playerglobal) — FP11.3 4/1, FP11.4–14 5/2, FP15–20 6/3 (параметры/необязательные).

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
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
<!-- source-links:end -->
