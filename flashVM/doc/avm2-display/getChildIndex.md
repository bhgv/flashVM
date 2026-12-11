# DisplayObjectContainer.getChildIndex

[Русский](getChildIndex.ru.md) · [AVM2 display](README.md)

```actionscript
getChildIndex(child:DisplayObject):int
```

Return the zero-based display index of the direct child `child`. An object outside the container or owned by a nested container raises `ArgumentError` #2025. The display list stays unchanged.

```actionscript
var index:int = group.getChildIndex(circle);
```

[Related API](getChildAt.md) · [Implementation](../../src/avm2/display.cpp)
