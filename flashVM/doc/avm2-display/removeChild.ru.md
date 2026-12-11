# DisplayObjectContainer.removeChild

[English](removeChild.md) · [Список отображения](README.ru.md)

```actionscript
removeChild(child:DisplayObject):DisplayObject
```

Отсоединяет непосредственного потомка и возвращает тот же объект. Его `parent` становится `null`. Ссылки из скрипта по-прежнему действуют. Чужой потомок вызывает `ArgumentError` № 2025.

```actionscript
var removed:DisplayObject = left.removeChild(panel);
```

[Связанный метод](removeChildAt.ru.md) · [Реализация](../../src/avm2/display_list.cpp)
