# DisplayObjectContainer.addChild

[Русский](addChild.ru.md) · [Display list](README.md)

```actionscript
addChild(child:DisplayObject):DisplayObject
```

Append `child` at the front. When already a direct child, move it to the final index. When owned by another same-context container, transfer it with its identity, local transform and playback state. Return the same child.

Inserting the container itself or one of its ancestors raises `ArgumentError` #2024. Both parents are updated after validation and allocation succeed.

```actionscript
right.addChild(panel);
```

[Related API](addChildAt.md) · [Implementation](../../src/avm2/display_list.cpp)
