# Graphics.curveTo

[Русский](curveTo.ru.md) · [AVM2 display](README.md)

```actionscript
curveTo(controlX:Number, controlY:Number, anchorX:Number, anchorY:Number):void
```

Append a quadratic Bézier curve from the current pen. `controlX` and `controlY` define the control point, and `anchorX` and `anchorY` define the final pen position. Both pairs are local pixel coordinates.

See the [display overview](README.md) for coordinate limits.

```actionscript
pen.curveTo(15, 43, 24, 43);
```

[Related API](lineTo.md) · [Implementation](../../src/avm2/graphics.cpp)
