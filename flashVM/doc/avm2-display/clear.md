# Graphics.clear

[Русский](clear.ru.md) · [AVM2 display](README.md)

```actionscript
clear():void
```

Remove the paths made with this Graphics object. Reset the pen to `(0, 0)` and disable fill and stroke. The owner and its display children remain in the scene.

```actionscript
pen.clear();
```

[Related API](beginFill.md) · [Implementation](../../src/avm2/graphics.cpp)
