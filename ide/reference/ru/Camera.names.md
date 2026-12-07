# Camera.names

[English](../en/Camera.names.md)

Читает массив с названием разрешённого устройства. До получения разрешения от хоста массив пуст.

## Синтаксис

```actionscript
names:Array
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 одну камеру, разрешённую хостом для контекста. Плееру SDL/V4L2 требуется явное разрешение.

## Пример

Разрешите камеру в приложении-хосте. Без разрешения Camera.get() возвращает null.

```actionscript
var names = Camera.names;
trace(names.length);
```

## См. также

[Camera](Camera.md) · [Camera.get](Camera.get.md) · [Camera.name](Camera.name.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CAMERA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#names)
