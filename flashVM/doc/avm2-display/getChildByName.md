# DisplayObjectContainer.getChildByName

[Русский](getChildByName.ru.md) · [Display list](README.md)

```actionscript
getChildByName(name:String):DisplayObject
```

Find the first direct child with the counted name, starting at index zero. Return `null` if no name matches. Duplicate names are resolved using the current painter order.

```actionscript
var panel:DisplayObject = left.getChildByName("twin");
```

[Related API](getChildAt.md) · [Implementation](../../src/avm2/display_list.cpp)
