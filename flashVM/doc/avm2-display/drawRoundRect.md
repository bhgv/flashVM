# Graphics.drawRoundRect

[Русский](drawRoundRect.ru.md) · [AVM2 display](README.md)

```actionscript
drawRoundRect(x:Number, y:Number, width:Number, height:Number,
              ellipseWidth:Number, ellipseHeight:Number = NaN):void
```

Append a rectangle whose opposite corners are `(x, y)` and `(x + width, y + height)` in local pixels. `ellipseWidth` and `ellipseHeight` are corner diameters in pixels. An omitted or `NaN` vertical diameter uses the horizontal diameter. FlashVM uses their magnitudes and limits each diameter to the corresponding side. A zero diameter yields square corners.

See the [display overview](README.md) for coordinate limits.

```actionscript
pen.drawRoundRect(0, 0, 16, 14, 12);
```

[Related API](drawRect.md) · [Implementation](../../src/avm2/graphics_shapes.cpp)
