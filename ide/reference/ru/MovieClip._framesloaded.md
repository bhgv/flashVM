# MovieClip._framesloaded

[English](../en/MovieClip._framesloaded.md)

Читает число кадров в установленном таймлайне. FlashVM публикует импортированный таймлайн после загрузки, поэтому число совпадает с `_totalframes` установленного содержимого.

## Синтаксис

```actionscript
clip._framesloaded:Number
```

## Результат и ошибки

Свойство доступно для чтения. Для наблюдения за ещё выполняющимся внешним запросом используйте события загрузчика.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._framesloaded);
```

[MovieClip](MovieClip.md) · [MovieClip._totalframes](MovieClip._totalframes.md) · [MovieClip.getBytesLoaded](MovieClip.getBytesLoaded.md) · [MovieClipLoader](../../../flashVM/doc/AVM1_MOVIE_LOADER.ru.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_CONTENT_INFO.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L131) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_framesloaded)
