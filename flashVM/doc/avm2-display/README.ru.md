# Сцена и векторные контуры AVM2

[English](README.md) · [Роадмап](../AVM2_ROADMAP.ru.md)

Сцена SWF 9 использует дерево FlashVM. `Sprite` и `MovieClip` содержат дочерние
объекты, `Shape` служит листом. У всех трёх свойство `graphics` возвращает один и тот
же объект при каждом чтении. Его команды добавляют контуры в нативную сцену, которую
растеризатор выводит при отрисовке.

Команды доступны в интерпретаторе AVM2 и JIT. Координаты контура заданы в
локальных пикселях. FlashVM принимает конечные координаты и рассчитанные
точки контура от −1 000 000 до +1 000 000. За пределами диапазона возникает
`ArgumentError` № 2004. Неверное число аргументов вызывает
`ArgumentError` № 1063. Изменения выполняются синхронно в контексте фильма.

[Собираемый пример и проверка пикселей](../../tests/fixtures/avm2/README.ru.md#сборка-тестов-graphics) · [Исходник примера](../../tests/fixtures/avm2/demo/GraphicsMovie.as)

### Создание объектов

[Shape](Shape.ru.md) · [Sprite](Sprite.ru.md) · [MovieClip](MovieClip.ru.md) · [SimpleButton](SimpleButton.ru.md) · [scale9Grid](scale9Grid.ru.md)

### DisplayObjectContainer

[addChild](addChild.ru.md) · [addChildAt](addChildAt.ru.md) · [contains](contains.ru.md) · [getChildAt](getChildAt.ru.md) · [getChildByName](getChildByName.ru.md) · [getChildIndex](getChildIndex.ru.md) · [removeChild](removeChild.ru.md) · [removeChildAt](removeChildAt.ru.md) · [setChildIndex](setChildIndex.ru.md) · [swapChildren](swapChildren.ru.md) · [swapChildrenAt](swapChildrenAt.ru.md)

Индекс 0 соответствует нижнему объекту. При перестановке из скрипта
таймлайн SWF сохраняет свои глубины, а маски ClipDepth продолжают действовать
в авторских диапазонах. Перестановка и перенос работают синхронно в одном
контексте фильма. Методы можно передавать как привязанные функции AS3.
Loader управляет списком сам и отклоняет изменения из скрипта с Error № 2069.

### Таймлайн

[play](play.ru.md) · [stop](stop.ru.md) · [nextFrame](nextFrame.ru.md) · [prevFrame](prevFrame.ru.md) · [gotoAndPlay](gotoAndPlay.ru.md) · [gotoAndStop](gotoAndStop.ru.md) · [addFrameScript](addFrameScript.ru.md) · [currentLabel](currentLabel.ru.md)

[addEventListener](addEventListener.ru.md) · [removeEventListener](removeEventListener.ru.md) · [hasEventListener](hasEventListener.ru.md)

На каждом тике AVM2 событие `Event.ENTER_FRAME` предшествует размещению
и конструкторам. Затем приходят `Event.FRAME_CONSTRUCTED`, скрипты новых
кадров и `Event.EXIT_FRAME`. Живой подписчик получает все три события
даже вне сцены при тике основного фильма. У них совпадают `target` и
`currentTarget`, фаза равна `EventPhase.AT_TARGET`. Номер для перехода
считается с единицы, индекс скрипта с нуля. Имена сцен, Stage и фазы
доставки описаны отдельно. [Собираемый тест](../../tests/fixtures/avm2/README.ru.md#сборка-тестов-таймлайна)

[Сцены, Stage и события](../AVM2_SCENES_EVENTS.ru.md)

### Graphics

[beginFill](beginFill.ru.md) · [endFill](endFill.ru.md) · [clear](clear.ru.md) · [lineStyle](lineStyle.ru.md) · [moveTo](moveTo.ru.md) · [lineTo](lineTo.ru.md) · [curveTo](curveTo.ru.md) · [drawRect](drawRect.ru.md) · [drawRoundRect](drawRoundRect.ru.md) · [drawCircle](drawCircle.ru.md) · [drawEllipse](drawEllipse.ru.md)

[beginGradientFill](beginGradientFill.ru.md) · [lineGradientStyle](lineGradientStyle.ru.md)

### Растры и геометрия

[Bitmap, BitmapData и beginBitmapFill](../AVM2_BITMAP_TIMER.ru.md#bitmapdata-и-bitmap) ·
[Point, Rectangle, трансформации, габариты, попадания](../AVM2_BITMAP_TIMER.ru.md#геометрия)

### Matrix

[Matrix](Matrix.ru.md) · [createGradientBox](createGradientBox.ru.md) · [createBox](createBox.ru.md) · [clone](clone.ru.md) · [concat](concat.ru.md) · [identity](identity.ru.md) · [rotate](rotate.ru.md) · [scale](scale.ru.md) · [translate](translate.ru.md)
