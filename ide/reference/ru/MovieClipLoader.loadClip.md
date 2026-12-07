# MovieClipLoader.loadClip

[English](../en/MovieClipLoader.loadClip.md)

Ставит загрузку в указанную цель. Экземпляр MovieClip может сохранить идентичность при замене содержимого.

## Синтаксис

```actionscript
loadClip(url:String, target:Object):Boolean
```

## Параметры

- `url` — Путь или адрес ресурса. Относительные пути разрешаются от исходного ролика.
- `target` — Экземпляр MovieClip, путь к клипу или неотрицательный номер уровня сцены.

## Результат и поведение

True означает принятие в очередь. Перед работой с новой шкалой дождитесь onLoadInit, для ошибок используйте onLoadError.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM поддерживает загрузчик в SWF 7–8 с установленным провайдером загрузки. Хост разрешает адреса и выдаёт события загрузки.

## Пример

Положите child.swf рядом с текущим роликом и запустите плеер с провайдером загрузки. В примерах создаётся клип preview.

```actionscript
var target = _root.createEmptyMovieClip("preview", 1);
var loader = new MovieClipLoader();
trace(loader.loadClip("child.swf", target));
```

## См. также

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.getProgress](MovieClipLoader.getProgress.md) · [MovieClipLoader.unloadClip](MovieClipLoader.unloadClip.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MOVIE_LOADER.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#loadClip%28%29)
