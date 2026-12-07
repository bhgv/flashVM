# Camera.index

[English](../en/Camera.index.md)

Читает численный индекс разрешённой камеры. FlashVM предоставляет слот 0.

## Синтаксис

```actionscript
index:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 одну камеру, разрешённую хостом для контекста. Плееру SDL/V4L2 требуется явное разрешение.

## Пример

Разрешите камеру в приложении-хосте. Без разрешения Camera.get() возвращает null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.index); }
```

## См. также

[Camera](Camera.md) · [Camera.names](Camera.names.md) · [Camera.get](Camera.get.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CAMERA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#index)
