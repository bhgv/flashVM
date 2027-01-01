# flash.display.BitmapData.dispose

[English](../en/flash.display.BitmapData.dispose.md)

Освобождает нативный буфер пикселей раньше сборки мусора. Переменные сценария могут по-прежнему хранить ссылку на объект.

## Синтаксис

```actionscript
image.dispose():Void
```

## Результат и ошибки

Первый вызов без возвращаемого значения. При последующем чтении свойств и многих операциях с пикселями возвращается −1. Объекты сцены, использующие этот растр, теряют его пиксели. Независимая копия сохраняется.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Освободите буфер и прочитайте его ширину. В Output появится `-1`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.dispose();
trace(image.width);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.clone](flash.display.BitmapData.clone.md) · [flash.display.BitmapData.width](flash.display.BitmapData.width.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L32) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#dispose%28%29)
