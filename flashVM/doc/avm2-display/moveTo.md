# Graphics.moveTo

[Русский](moveTo.ru.md) · [AVM2 display](README.md)

```actionscript
moveTo(x:Number, y:Number):void
```

Move the pen to local pixel coordinates `(x, y)` and start a subpath without a connecting edge.

See the [display overview](README.md) for coordinate limits.

```actionscript
pen.moveTo(6, 43);
```

[Related API](lineTo.md) · [Implementation](../../src/avm2/graphics.cpp)
