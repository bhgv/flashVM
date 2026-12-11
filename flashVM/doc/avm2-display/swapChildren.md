# DisplayObjectContainer.swapChildren

[Русский](swapChildren.ru.md) · [Display list](README.md)

```actionscript
swapChildren(child1:DisplayObject, child2:DisplayObject):void
```

Exchange the indices of two direct children and keep the other positions. A foreign child raises `ArgumentError` #2025. Passing the same direct child twice leaves the order as it was.

```actionscript
left.swapChildren(amber, violet);
```

[Related API](swapChildrenAt.md) · [Implementation](../../src/avm2/display_list.cpp)
