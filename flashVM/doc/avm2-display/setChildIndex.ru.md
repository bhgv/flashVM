# DisplayObjectContainer.setChildIndex

[English](setChildIndex.md) · [Список отображения](README.ru.md)

```actionscript
setChildIndex(child:DisplayObject, index:int):void
```

Перемещает непосредственного потомка на итоговый индекс и сохраняет относительный порядок остальных детей. Допустимы индексы от нуля до `numChildren - 1`. Недопустимый индекс вызывает `RangeError` № 2006. Чужой потомок вызывает `ArgumentError` № 2025.

```actionscript
left.setChildIndex(panel, 0);
```

[Связанный метод](swapChildren.ru.md) · [Реализация](../../src/avm2/display_list.cpp)
