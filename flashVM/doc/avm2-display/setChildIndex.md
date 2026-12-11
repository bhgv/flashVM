# DisplayObjectContainer.setChildIndex

[Русский](setChildIndex.ru.md) · [Display list](README.md)

```actionscript
setChildIndex(child:DisplayObject, index:int):void
```

Move the direct child to its final index, preserving the relative order of the other children. Valid indices run from zero to `numChildren - 1`. An invalid index raises `RangeError` #2006. A child absent from this container raises `ArgumentError` #2025.

```actionscript
left.setChildIndex(panel, 0);
```

[Related API](swapChildren.md) · [Implementation](../../src/avm2/display_list.cpp)
