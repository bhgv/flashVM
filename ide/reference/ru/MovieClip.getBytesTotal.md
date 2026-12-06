# MovieClip.getBytesTotal

[English](../en/MovieClip.getBytesTotal.md)

Читает размер сохранённого внешнего содержимого клипа в байтах.

## Синтаксис

```actionscript
clip.getBytesTotal():Number
```

## Результат и ошибки

Возвращает размер распакованного SWF, байты закодированного изображения, ноль после явной выгрузки или undefined, когда размер источника неизвестен. FlashVM публикует завершённый импорт, поэтому значения загруженного и общего объёма совпадают. Ход запроса отслеживайте через загрузчик роликов.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. У пустого клипа нет внешнего содержимого. Повторите вызов после загрузки ролика, чтобы получить размер. В журнале появится `undefined`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.getBytesTotal());
```

[MovieClip](MovieClip.md) · [MovieClip.getBytesLoaded](MovieClip.getBytesLoaded.md) · [MovieClip.getSWFVersion](MovieClip.getSWFVersion.md) · [MovieClip._url](MovieClip._url.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_CONTENT_INFO.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_content_methods.cpp#L42) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getBytesTotal%28%29)
