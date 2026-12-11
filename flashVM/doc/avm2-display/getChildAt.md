# DisplayObjectContainer.getChildAt

[Русский](getChildAt.ru.md) · [AVM2 display](README.md)

```actionscript
getChildAt(index:int):DisplayObject
```

Return the direct child at zero-based `index` in display order. Index 0 is the bottommost child. An index outside `0 <= index < numChildren` raises `RangeError` #2006. The display list stays unchanged.

```actionscript
var bottom:DisplayObject = group.getChildAt(0);
```

[Related API](getChildIndex.md) · [Implementation](../../src/avm2/display.cpp)
