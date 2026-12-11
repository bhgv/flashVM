# Shape

[English](Shape.md) · [Сцена AVM2](README.ru.md)

```actionscript
new Shape()
```

Создаёт лист сцены со своим свойством `graphics`. Фигура принадлежит вызвавшему фильму и остаётся вне списка отображения до добавления в контейнер. Ссылка на перо удерживает фигуру.

```actionscript
var circle:Shape = new Shape();
```

[Родственный метод](beginFill.ru.md) · [Реализация](../../src/avm2/display_types.cpp)
