# Context3D.drawToBitmapData

[English](AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.md) · [Stage3D](AVM2_STAGE3D.ru.md) · [Выбор цели](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) · [Нативная копия](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.ru.md)

```actionscript
context.drawToBitmapData(destination:BitmapData):void
```

Ранняя сигнатура FP11.0 / SWF13 (один параметр). Синхронно в потоке владельца текущего настроенного Context3D после рисования до present. Назначение — живая изменяемая BitmapData той же VM; владение не передаётся. Копируется активный цвет backbuffer или выбранной грани текстуры слева сверху. Копия ограничена меньшими шириной и высотой, без масштабирования. Пиксели вне пересечения сохраняются. Для непрозрачной BitmapData alpha копии устанавливается в 255. Эталон FlashVM хранит straight RGBA8; автоматическое преобразование в premultiplied не заявлено.

Удерживаемое AS3-назначение использует общую C-операцию снимка/копии для интерпретатора и JIT. Байты источника и назначения учитываются в бюджете исполнения. Отказ до публикации не меняет пиксели назначения; существующая lock сохраняет показываемый снимок до unlock. Не выводит кадр, не меняет цель и depth/stencil. Для выбранной текстуры раннего профиля до чтения требуется первая очистка.

Неверный тип/null вызывает TypeError; удалённая/неверная BitmapData — ArgumentError; удалённый контекст или отсутствие обязательной очистки текстуры — Error. Отказы выделения и чтения передаются вызывающему. На графическом устройстве операция может быть дорогой; эталон только CPU. Чтение после present на всех исторических устройствах/профилях, поздние параметры прямоугольника и точки назначения AIR, GPU и совпадение цвета Adobe пока не заявлены. Исторический контекст: [справка AIR AS3](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#drawToBitmapData()) описывает снимок текущего буфера и поздние параметры AIR 25; здесь реализуется только ранняя форма с одним параметром.

```actionscript
var image:BitmapData = new BitmapData(2, 2, true, 0);
context.drawTriangles(indices, 0, 1);
context.drawToBitmapData(image);
context.present();
```

Предполагаются настроенная очищенная цель, корректные привязки программы и индексы. [Полный пример](../examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) проверяет снимки текстуры и back, ограничение копии и отказы назначения. [Управляемый адаптер](../src/avm2/stage3d_readback.cpp) · [Нативный договор](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.ru.md).

[SWF26 / FP15](SWF26_SUBSET.ru.md#preserve) допускает рисование и чтение без первой очистки при подходящем профиле выбора и вызова. Там же приведены условия переноса D24S8.
