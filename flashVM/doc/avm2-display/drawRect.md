# Graphics.drawRect

[Русский](drawRect.ru.md) · [AVM2 display](README.md)

```actionscript
drawRect(x:Number, y:Number, width:Number, height:Number):void
```

Append a rectangle starting at `(x, y)` and extending by `width` and `height` in local pixels. Signed dimensions extend in the specified direction. The current paint styles are used.

See the [display overview](README.md) for coordinate limits.

```actionscript
pen.drawRect(2, 2, 18, 18);
```

[Related API](drawRoundRect.md) · [Implementation](../../src/avm2/graphics_shapes.cpp)
