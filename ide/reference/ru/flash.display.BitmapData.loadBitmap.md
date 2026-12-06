# flash.display.BitmapData.loadBitmap

[English](../en/flash.display.BitmapData.loadBitmap.md)

Читает экспортированный растр из библиотеки символов SWF текущего клипа. Полученные пиксели можно редактировать независимо.

## Синтаксис

```actionscript
flash.display.BitmapData.loadBitmap(id:String):BitmapData
```

## Параметры

- `id` — Имя экспорта растра из SWF. Для выбора библиотеки FlashVM использует ближайший активный получатель MovieClip.

## Результат и ошибки

Возвращает новый BitmapData со своими пикселями. Отсутствующий экспорт, символ другого типа или освобождённый ресурс дают null. Правки результата сохраняют оригинал в SWF и другие загруженные копии.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Экспортируйте растр шириной 3 пикселя как `Badge` в том же SWF, где выполняется сценарий. В Output появится `3`. При отсутствии экспорта сработает вторая ветка.

```actionscript
var badge = flash.display.BitmapData.loadBitmap("Badge");
if (badge) {
    trace(badge.width);
} else {
    trace("Missing bitmap export");
}
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.decodeImage](flash.display.BitmapData.decodeImage.md) · [flash.display.BitmapData.clone](flash.display.BitmapData.clone.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_LOAD_RESOURCE.md) · [Реализация](../../../flashVM/src/standard/bitmap.cpp#L195) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#loadBitmap%28%29)
