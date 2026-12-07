# MovieClipLoader

[English](../en/MovieClipLoader.md)

Запрашивает SWF или поддерживаемое изображение для существующего MovieClip или номерного уровня. Подпишитесь на события загрузки для статуса передачи и первого кадра.

## Синтаксис

```actionscript
MovieClipLoader()
```

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM поддерживает загрузчик в SWF 7–8 с установленным провайдером загрузки. Хост разрешает адреса и выдаёт события загрузки.

## Пример

Положите child.swf рядом с текущим роликом и запустите плеер с провайдером загрузки. В примерах создаётся клип preview.

```actionscript
var target = _root.createEmptyMovieClip("preview", 1);
var loader = new MovieClipLoader();
var listener = new Object();
listener.onLoadInit = function(clip) { trace(clip._name); };
loader.addListener(listener);
loader.loadClip("child.swf", target);
```

## См. также

[MovieClipLoader.loadClip](MovieClipLoader.loadClip.md) · [MovieClipLoader.getProgress](MovieClipLoader.getProgress.md) · [MovieClipLoader.unloadClip](MovieClipLoader.unloadClip.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MOVIE_LOADER.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html)
