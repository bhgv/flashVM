# Camera.get

[English](../en/Camera.get.md)

Возвращает камеру, разрешённую для контекста. Без разрешения или при другом индексе возвращается null.

## Синтаксис

```actionscript
get([index:Number]):Camera
```

## Параметры

- `index` — Необязательный индекс устройства. FlashVM предоставляет один разрешённый слот с индексом 0. При пропуске выбирается этот слот.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 одну камеру, разрешённую хостом для контекста. Плееру SDL/V4L2 требуется явное разрешение.

## Пример

Разрешите камеру в приложении-хосте. Без разрешения Camera.get() возвращает null.

```actionscript
var camera = Camera.get(0);
if (camera) { trace(camera.name); }
```

## См. также

[Camera](Camera.md) · [Camera.names](Camera.names.md) · [Camera.index](Camera.index.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CAMERA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#get%28%29)
