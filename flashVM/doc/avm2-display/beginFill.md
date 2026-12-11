# Graphics.beginFill

[Русский](beginFill.ru.md) · [AVM2 display](README.md)

```actionscript
beginFill(color:uint, alpha:Number = 1):void
```

Use the low 24 bits of `color` as RGB for subsequent paths. `alpha` is opacity from 0 to 1 and is clamped to that interval. Previously drawn paths keep their styles.

```actionscript
pen.beginFill(0x0000cc, 0.5);
```

[Related API](endFill.md) · [Implementation](../../src/avm2/graphics.cpp)
