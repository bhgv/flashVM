# DisplayObjectContainer.addChildAt

[English](addChildAt.md) · [Список отображения](README.ru.md)

```actionscript
addChildAt(child:DisplayObject, index:int):DisplayObject
```

Вставляет `child` по индексу `index` со сдвигом остальных детей. Допустимы индексы от нуля до `numChildren` включительно. Вставка своего потомка на `numChildren` перемещает его на передний план. При успешном переносе старый родитель теряет потомка, результатом остаётся тот же объект. Недопустимый индекс вызывает `RangeError` № 2006.

Попытка вставить самого себя или предка вызывает `ArgumentError` № 2024. Изменения обоих родителей публикуются после проверки и выделения памяти.

```actionscript
right.addChildAt(panel, 0);
```

[Связанный метод](addChild.ru.md) · [Реализация](../../src/avm2/display_list.cpp)
