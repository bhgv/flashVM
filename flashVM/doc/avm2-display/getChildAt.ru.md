# DisplayObjectContainer.getChildAt

[English](getChildAt.md) · [Сцена AVM2](README.ru.md)

```actionscript
getChildAt(index:int):DisplayObject
```

Возвращает непосредственного потомка по индексу `index` в порядке отображения. Индекс 0 соответствует нижнему объекту. За пределами `0 <= index < numChildren` возникает `RangeError` № 2006. Список детей сохраняется.

```actionscript
var bottom:DisplayObject = group.getChildAt(0);
```

[Родственный метод](getChildIndex.ru.md) · [Реализация](../../src/avm2/display.cpp)
