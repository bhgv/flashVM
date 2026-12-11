# Matrix.translate

[Русский](translate.ru.md) · [AVM2 display](README.md)

```actionscript
translate(dx:Number, dy:Number):void
```

Add `dx` and `dy` local pixels to `tx` and `ty`. The four linear coefficients keep their existing values.

```actionscript
m.translate(2, 1);
```

[Related API](createBox.md) · [Implementation](../../src/avm2/matrix.cpp)
