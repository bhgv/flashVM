# Graphics.endFill

[Русский](endFill.ru.md) · [AVM2 display](README.md)

```actionscript
endFill():void
```

End the current fill and disable fill for subsequent paths. Existing geometry keeps its fill. The stroke and pen position are preserved.

```actionscript
pen.endFill();
```

[Related API](beginFill.md) · [Implementation](../../src/avm2/graphics.cpp)
