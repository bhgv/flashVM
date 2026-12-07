# Camera.muted

[English](../en/Camera.muted.md)

Проверяет, недоступны ли сейчас кадры. При смене доступности во время работы onStatus принимает Camera.Muted или Camera.Unmuted.

## Синтаксис

```actionscript
muted:Boolean
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 одну камеру, разрешённую хостом для контекста. Плееру SDL/V4L2 требуется явное разрешение.

## Пример

Разрешите камеру в приложении-хосте. Без разрешения Camera.get() возвращает null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.muted); }
```

## См. также

[Camera](Camera.md) · [Camera.currentFps](Camera.currentFps.md) · [Video.clear](Video.clear.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CAMERA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#muted)
