# Context3D.drawTriangles

[English](AVM2_CONTEXT3D_DRAW_TRIANGLES.md) · [Нативный API](GRAPHICS_DRAW.ru.md) ·
[Туториал AS3](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```actionscript
context.drawTriangles(indexBuffer:IndexBuffer3D, firstIndex:int = 0,
                      numTriangles:int = -1):void
```

Допуск FP11.0 / SWF13. Буфер должен принадлежать этому точному живому Context3D.
firstIndex — позиция индекса; -1 рисует все оставшиеся полные тройки, ноль
проверяет поверхность и диапазон/буфер без выполнения шейдера. Dispose,
чужой буфер, неверный диапазон, отсутствующее привязывание или недопустимое
нативное состояние дают соответствующее исключение Stage3D. Выбранная
Program3D, нужные привязки и банки констант используются одной C-функцией
в интерпретаторе и JIT:
[fvm_graphics_device_draw_triangles_counted](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.ru.md).
Callback учитывает существующий бюджет VM и остановку worker.
Синхронно, атомарно при отказе, меняет активную цель; для back требуется явный present. Цель текстуры
требует успешной ненулевой очистки перед непустым draw.
Программный режим с необязательным [D24S8 и depth test](AVM2_CONTEXT3D_DEPTH.ru.md),
с [stencil](AVM2_CONTEXT3D_STENCIL.ru.md) и [tex](AVM2_CONTEXT3D_SET_TEXTURE_AT.ru.md); с [выводом в текстуру](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md); без GPU, автоматического LOD, композиции
Stage и подтверждённой попиксельной эквивалентности Adobe.

[Состояния конвейера AS3](AVM2_CONTEXT3D_PIPELINE.ru.md).

[SWF26 / FP15](SWF26_SUBSET.ru.md#preserve) допускает рисование и чтение без первой очистки при подходящем профиле выбора и вызова. Там же приведены условия переноса D24S8.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_counted` | function | [include/flashvm/graphics_draw.h:90](../include/flashvm/graphics_draw.h#L90) |
<!-- source-links:end -->
