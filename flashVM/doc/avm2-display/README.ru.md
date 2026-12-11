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

[Shape](Shape.ru.md) · [Sprite](Sprite.ru.md) · [MovieClip](MovieClip.ru.md)

### DisplayObjectContainer

[getChildAt](getChildAt.ru.md) · [getChildIndex](getChildIndex.ru.md) · [removeChildAt](removeChildAt.ru.md) · [contains](contains.ru.md)

### Graphics

[beginFill](beginFill.ru.md) · [endFill](endFill.ru.md) · [clear](clear.ru.md) · [lineStyle](lineStyle.ru.md) · [moveTo](moveTo.ru.md) · [lineTo](lineTo.ru.md) · [curveTo](curveTo.ru.md) · [drawRect](drawRect.ru.md) · [drawRoundRect](drawRoundRect.ru.md) · [drawCircle](drawCircle.ru.md) · [drawEllipse](drawEllipse.ru.md)

[beginGradientFill](beginGradientFill.ru.md) · [lineGradientStyle](lineGradientStyle.ru.md)

### Matrix

[Matrix](Matrix.ru.md) · [createGradientBox](createGradientBox.ru.md) · [createBox](createBox.ru.md) · [clone](clone.ru.md) · [concat](concat.ru.md) · [identity](identity.ru.md) · [rotate](rotate.ru.md) · [scale](scale.ru.md) · [translate](translate.ru.md)
