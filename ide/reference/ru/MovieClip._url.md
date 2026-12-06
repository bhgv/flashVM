# MovieClip._url

[English](../en/MovieClip._url.md)

Читает адрес источника ближайшего клипа, для которого он известен. Дочерний клип загруженного ролика может унаследовать его адрес.

## Синтаксис

```actionscript
clip._url:String
```

## Результат и ошибки

Свойство доступно для чтения. FlashVM может хранить абсолютный путь к файлу, итоговый URL после перенаправлений или адрес от встраивающего приложения. Для нативного содержимого без адреса возвращается пустая строка.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код в SWF, прочитанном из файла. В Output появится адрес, унаследованный от загруженного таймлайна.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._url);
```

[MovieClip](MovieClip.md) · [MovieClip.getSWFVersion](MovieClip.getSWFVersion.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_NAMED_PROPERTIES.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_location.cpp#L9) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_url)
