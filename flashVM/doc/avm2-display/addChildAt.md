# DisplayObjectContainer.addChildAt

[Русский](addChildAt.ru.md) · [Display list](README.md)

```actionscript
addChildAt(child:DisplayObject, index:int):DisplayObject
```

Insert `child` at `index` and shift intervening children in painter order. The range is zero through `numChildren` inclusive. Inserting a current child at `numChildren` moves it to the front. A successful transfer removes it from its previous parent and returns the same object. An invalid index raises `RangeError` #2006.

Inserting the container itself or one of its ancestors raises `ArgumentError` #2024. Both parents are updated after validation and allocation succeed.

```actionscript
right.addChildAt(panel, 0);
```

[Related API](addChild.md) · [Implementation](../../src/avm2/display_list.cpp)
