# DisplayObjectContainer.removeChildAt

[Русский](removeChildAt.ru.md) · [AVM2 display](README.md)

```actionscript
removeChildAt(index:int):DisplayObject
```

Detach and return the direct child at zero-based `index`. The removed object's `parent` becomes `null`. References held by the script still reach the object and remaining children keep their relative order. An index outside `0 <= index < numChildren` raises `RangeError` #2006 before removal.

```actionscript
var removed:DisplayObject = group.removeChildAt(0);
```

[Related API](getChildAt.md) · [Implementation](../../src/avm2/display.cpp)
