# DisplayObjectContainer.swapChildren

[English](swapChildren.md) · [Список отображения](README.ru.md)

```actionscript
swapChildren(child1:DisplayObject, child2:DisplayObject):void
```

Меняет местами двух непосредственных потомков, сохраняя остальные позиции. Чужой потомок вызывает `ArgumentError` № 2025. Две ссылки на одного потомка сохраняют порядок.

```actionscript
left.swapChildren(amber, violet);
```

[Связанный метод](swapChildrenAt.ru.md) · [Реализация](../../src/avm2/display_list.cpp)
