# API 3D. Stage3D и Context3D

![Индексы выбирают позиции, а fc0 задаёт цвет](images/flash-3d-api-pipeline.svg)

**Доступность.** AS3, базовый профиль FP11.0 / SWF 13. Импортируйте flash.display.Stage3D, flash.display3D.* и flash.events.*. Все вызовы выполняются в потоке владельца VM. Создание завершается асинхронно. Остальные перечисленные вызовы синхронны. Здесь приведены сигнатуры базового профиля.

## Запрос и настройка

```as3
Stage3D.requestContext3D(mode:String = "auto"):void
Context3D.configureBackBuffer(width:int, height:int, antiAlias:int,
                              enableDepthAndStencil:Boolean = true):void
Context3D.dispose(recreate:Boolean = true):void
```

Перед обращением по индексу проверьте stage.stage3Ds.length. На слое слушайте Event.CONTEXT3D_CREATE и ErrorEvent.ERROR. При успехе прочитайте plane.context3D. Неизвестный режим вызывает ArgumentError.

Режим `AUTO` учитывает настройку хоста на момент постановки запроса в очередь. По умолчанию FlashVM пробует аппаратный GLES 3 и при его недоступности переходит на CPU. Режим `SOFTWARE` всегда выбирает CPU FlashVM, даже если хост разрешил программный GL для диагностики. В этом диагностическом режиме программный GL сообщает `Software (FlashVM GLES 3 diagnostic)`. Остальные [значения driverInfo](flash-3d-start.ru.md) позволяют отличить аппаратный режим от CPU. Закрытый контекст сообщает `Disposed`.

Начиная с FP12 / SWF 23 метод `requestContext3DMatchingProfiles(profiles:Vector.<String>)` требует аппаратного контекста. Сначала установите обработчик создания. Передайте непустой вектор известных имён. FlashVM рассматривает первый встреченный `baseline` или `baselineConstrained`. Если ни одного из них нет или аппаратная проверка не удалась, корректный запрос завершится событием ErrorEvent.ERROR. Чтобы разрешить CPU, при таком событии один раз отправьте обычный запрос AUTO. См. [Stage3D](../../flashVM/doc/AVM2_STAGE3D.ru.md) и [подбор профиля](../../flashVM/doc/AVM2_STAGE3D_PROFILE_MATCHING.ru.md).

Размеры по каждой оси от 1 до 4096 пикселей с учётом общего ограничения устройства в 32 МиБ. Для одного отсчёта укажите antiAlias 0, для нескольких допустимы 2, 4 и 8. Значение true добавляет глубину и трафарет. Успешная [настройка](../../flashVM/doc/AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) заменяет поверхности и сбрасывает состояние. При закрытии ресурсы сразу становятся недействительны. Можно поставить в очередь повторное создание.

## Привязка данных и кода

```as3
createVertexBuffer(numVertices:int, data32PerVertex:int):VertexBuffer3D
createIndexBuffer(numIndices:int):IndexBuffer3D
setVertexBufferAt(index:int, buffer:VertexBuffer3D, bufferOffset:int = 0,
                  format:String = "float4"):void
createProgram():Program3D
Program3D.upload(vertexProgram:ByteArray, fragmentProgram:ByteArray):void
setProgram(program:Program3D):void
```

Размеры буферов положительны. На вершину приходится от 1 до 64 слов. При [загрузке](../../flashVM/doc/AVM2_STAGE3D_BUFFERS.ru.md) данные копируются. Индекс должен помещаться в uint16. [Слот](../../flashVM/doc/AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md) от 0 до 7 задаёт вход от va0 до va7. Смещение измеряется словами внутри вершины. Для снятия привязки передайте null. Контекст удерживает выбранные ресурсы. Используйте ресурсы, созданные именно этим живым контекстом.

Передайте полные [программы AGAL1](../../flashVM/doc/AVM2_PROGRAM3D_UPLOAD.ru.md) с порядком байтов от младшего к старшему. Ошибка в паре вызывает ArgumentError и сохраняет старую пару. Для fc0 загрузите один регистр из четырёх чисел через [setProgramConstantsFromVector](../../flashVM/doc/AVM2_CONTEXT3D_SET_CONSTANTS_VECTOR.ru.md).

## Рисование и показ

```as3
ctx.setDepthTest(true, Context3DCompareMode.LESS);
ctx.clear(0, 0, 1, 1, 1, 0);
ctx.drawTriangles(ib, 3, 1);
ctx.present();
```

Если настроены программа, атрибуты, константы и глубина, а буфер содержит две допустимые грани, будет выбрана вторая. Метод [drawTriangles](../../flashVM/doc/AVM2_CONTEXT3D_DRAW_TRIANGLES.ru.md) принимает IndexBuffer3D, первый индекс firstIndex (по умолчанию 0) и число треугольников numTriangles (по умолчанию -1 для всех оставшихся полных троек). Ноль проверяет диапазон без запуска шейдера. Ошибки диапазона, отсутствующие привязки и устаревшие ресурсы прерывают вызов без частичного рисунка.

Clear принимает RGBA и глубину в диапазоне [0,1], значение трафарета и необязательную маску. Значения 1, 2 и 4 выбирают цвет, глубину и трафарет соответственно. Present публикует задний буфер. Для двух проходов [выберите текстуру](../../flashVM/doc/AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md), очистите её, нарисуйте сцену, [вернитесь к заднему буферу](../../flashVM/doc/AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.ru.md) и только тогда читайте из этой текстуры. См. [исходник SWF](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as).

[Назад](flash-3d-api-camera.ru.md) · [Дальше](flash-3d-api-host.ru.md) · [К урокам](flash-3d-start.ru.md) · [English](flash-3d-api-pipeline.md)
