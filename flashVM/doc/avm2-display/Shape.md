# Shape

[Русский](Shape.ru.md) · [AVM2 display](README.md)

```actionscript
new Shape()
```

Create a drawable scene leaf with its own `graphics` property. It belongs to the calling movie and is detached until added to a container. Its pen keeps the leaf alive while referenced by script.

```actionscript
var circle:Shape = new Shape();
```

[Related API](beginFill.md) · [Implementation](../../src/avm2/display_types.cpp)
