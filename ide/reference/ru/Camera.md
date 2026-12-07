# Camera

[English](../en/Camera.md)

Находит камеру, предоставленную ролику, и позволяет использовать её как источник Video. Доступом к устройству управляет хост.

## Синтаксис

```actionscript
Camera
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 одну камеру, разрешённую хостом для контекста. Плееру SDL/V4L2 требуется явное разрешение.

## Пример

Разместите Video с именем screen на шкале времени и разрешите плееру доступ к камере.

```actionscript
var camera = Camera.get();
if (camera) { screen.attachVideo(camera); }
```

## См. также

[Camera.get](Camera.get.md) · [Camera.names](Camera.names.md) · [Camera.setMode](Camera.setMode.md) · [Video.attachVideo](Video.attachVideo.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CAMERA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html)
