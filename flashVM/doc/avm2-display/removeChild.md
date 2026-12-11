# DisplayObjectContainer.removeChild

[Русский](removeChild.ru.md) · [Display list](README.md)

```actionscript
removeChild(child:DisplayObject):DisplayObject
```

Detach a direct child and return the same object. Its parent becomes `null`. References held by the script still reach the detached object. A foreign child raises `ArgumentError` #2025.

```actionscript
var removed:DisplayObject = left.removeChild(panel);
```

[Related API](removeChildAt.md) · [Implementation](../../src/avm2/display_list.cpp)
