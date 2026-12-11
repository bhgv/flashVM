# DisplayObjectContainer.contains

[Русский](contains.ru.md) · [AVM2 display](README.md)

```actionscript
contains(child:DisplayObject):Boolean
```

Return `true` for the container itself or a descendant at any depth. The implementation returns `false` for `null` and for objects outside the container. Membership is read from parent links.

```actionscript
trace(group.contains(circle));
```

[Related API](getChildIndex.md) · [Implementation](../../src/avm2/display.cpp)
