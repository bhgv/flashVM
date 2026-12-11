# DisplayObjectContainer.swapChildrenAt

[English](swapChildrenAt.md) · [Список отображения](README.ru.md)

```actionscript
swapChildrenAt(index1:int, index2:int):void
```

Меняет местами потомков по двум индексам с отсчётом от нуля. Оба индекса должны быть меньше `numChildren`. Недопустимый индекс вызывает `RangeError` № 2006. Равные допустимые индексы сохраняют порядок.

```actionscript
left.swapChildrenAt(0, 2);
```

[Связанный метод](swapChildren.ru.md) · [Реализация](../../src/avm2/display_list.cpp)
