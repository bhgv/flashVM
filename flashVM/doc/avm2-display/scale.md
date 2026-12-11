# Matrix.scale

[Русский](scale.ru.md) · [AVM2 display](README.md)

```actionscript
scale(sx:Number, sy:Number):void
```

Scale the output coordinates of the existing matrix by `sx` and `sy`. Translation is scaled by the same axis multipliers.

```actionscript
m.scale(2, 3);
```

[Related API](createBox.md) · [Implementation](../../src/avm2/matrix.cpp)
