# DisplayObjectContainer.swapChildrenAt

[Русский](swapChildrenAt.ru.md) · [Display list](README.md)

```actionscript
swapChildrenAt(index1:int, index2:int):void
```

Exchange the two zero-based child indices. Both are below `numChildren`. An invalid index raises `RangeError` #2006. Equal valid indices leave the order as it was.

```actionscript
left.swapChildrenAt(0, 2);
```

[Related API](swapChildren.md) · [Implementation](../../src/avm2/display_list.cpp)
