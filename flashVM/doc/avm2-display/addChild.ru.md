# DisplayObjectContainer.addChild

[English](addChild.md) · [Список отображения](README.ru.md)

```actionscript
addChild(child:DisplayObject):DisplayObject
```

Помещает `child` на передний план. Своего потомка перемещает на последний индекс, из другого контейнера того же контекста переносит с сохранением идентичности, локального преобразования и состояния проигрывания. Возвращает того же потомка.

Попытка вставить самого себя или предка вызывает `ArgumentError` № 2024. Изменения обоих родителей публикуются после проверки и выделения памяти.

```actionscript
right.addChild(panel);
```

[Связанный метод](addChildAt.ru.md) · [Реализация](../../src/avm2/display_list.cpp)
