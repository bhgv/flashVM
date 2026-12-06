# MovieClip.getSWFVersion

[English](../en/MovieClip.getSWFVersion.md)

Читает версию формата SWF для клипа.

## Синтаксис

```actionscript
clip.getSWFVersion():Number
```

## Результат и ошибки

Загруженное содержимое даёт версию из собственного заголовка SWF. Для изображения и выгруженного содержимого вернётся −1. Обычный клип использует версию своей библиотеки или активного профиля исходного ролика. Если версия неизвестна, вернётся −1.

## Доступность

Классический Flash Player 7+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код в SWF 8. Дочерний клип использует профиль ролика. В Output появится `8`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.getSWFVersion());
```

[MovieClip](MovieClip.md) · [MovieClip.getBytesTotal](MovieClip.getBytesTotal.md) · [MovieClip._url](MovieClip._url.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_CONTENT_INFO.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_content_methods.cpp#L49) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getSWFVersion%28%29)
