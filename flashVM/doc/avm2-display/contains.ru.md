# DisplayObjectContainer.contains

[English](contains.md) · [Сцена AVM2](README.ru.md)

```actionscript
contains(child:DisplayObject):Boolean
```

Возвращает `true` для самого контейнера или потомка на любой глубине. FlashVM возвращает `false` для `null` и объектов вне контейнера. Принадлежность проверяется по цепочке родителей.

```actionscript
trace(group.contains(circle));
```

[Родственный метод](getChildIndex.ru.md) · [Реализация](../../src/avm2/display.cpp)
