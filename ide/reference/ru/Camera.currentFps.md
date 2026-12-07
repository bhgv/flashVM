# Camera.currentFps

[English](../en/Camera.currentFps.md)

Читает частоту фактически полученных кадров в секунду. FlashVM учитывает до 16 кадров и выдаёт ноль до двух кадров с метками времени, при отключении или после секунды без кадров.

## Синтаксис

```actionscript
currentFps:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 одну камеру, разрешённую хостом для контекста. Плееру SDL/V4L2 требуется явное разрешение.

## Пример

Разрешите камеру в приложении-хосте. Без разрешения Camera.get() возвращает null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.currentFps); }
```

## См. также

[Camera](Camera.md) · [Camera.fps](Camera.fps.md) · [Camera.muted](Camera.muted.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CAMERA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#currentFps)
