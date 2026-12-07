# Video._parent

[English](../en/Video._parent.md)

Читает MovieClip, содержащий экземпляр Video.

## Синтаксис

```actionscript
_parent:MovieClip
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Оба плеера используют отображение и декодеры SWF во FlashVM. Дополнительные кодеки MEDIA, камеры и провайдеры потоков зависят от хоста.

## Пример

Перед запуском разместите созданный в редакторе Video с именем screen на той же шкале времени.

```actionscript
trace(screen._parent._name);
```

## См. также

[Video](Video.md) · [MovieClip._parent](MovieClip._parent.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#_parent)
