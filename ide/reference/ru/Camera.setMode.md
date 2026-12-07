# Camera.setMode

[English](../en/Camera.setMode.md)

Запрашивает новый размер кадра и частоту для текущего устройства. Хост согласует и применяет изменение между вызовами скрипта.

## Синтаксис

```actionscript
setMode([width:Number], [height:Number], [fps:Number], [favorArea:Boolean]):Void
```

## Параметры

- `width` — Запрошенная ширина в пикселях, по умолчанию 160.
- `height` — Запрошенная высота в пикселях, по умолчанию 120.
- `fps` — Запрошенная частота кадров в секунду, по умолчанию 15.
- `favorArea` — True отдаёт приоритет размеру кадра. False может отдать приоритет частоте, если драйвер сообщает дискретные варианты. По умолчанию true.

## Результат и поведение

Задаёт запрос. Чтобы узнать параметры получаемого потока, прочитайте width, height и currentFps после получения новых кадров.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 одну камеру, разрешённую хостом для контекста. Плееру SDL/V4L2 требуется явное разрешение.

## Пример

Разрешите камеру в приложении-хосте. Без разрешения Camera.get() возвращает null.

```actionscript
var camera = Camera.get();
if (camera) { camera.setMode(320, 240, 15, true); }
```

## См. также

[Camera](Camera.md) · [Camera.width](Camera.width.md) · [Camera.height](Camera.height.md) · [Camera.currentFps](Camera.currentFps.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CAMERA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#setMode%28%29)
