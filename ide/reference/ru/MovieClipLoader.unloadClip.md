# MovieClipLoader.unloadClip

[English](../en/MovieClipLoader.unloadClip.md)

Отменяет ожидающую загрузку и очищает указанную цель. Для номерного уровня удаляет этот уровень.

## Синтаксис

```actionscript
unloadClip(target:Object):Boolean
```

## Параметры

- `target` — Экземпляр MovieClip, путь к клипу или неотрицательный номер уровня сцены.

## Результат и поведение

Возвращает признак принятия выгрузки. Удаление уровня сохраняет остальные уровни.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM поддерживает загрузчик в SWF 7–8 с установленным провайдером загрузки. Хост разрешает адреса и выдаёт события загрузки.

## Пример

Положите child.swf рядом с текущим роликом и запустите плеер с провайдером загрузки. В примерах создаётся клип preview.

```actionscript
var target = _root.createEmptyMovieClip("preview", 1);
var loader = new MovieClipLoader();
loader.loadClip("child.swf", target);
trace(loader.unloadClip(target));
```

## См. также

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.loadClip](MovieClipLoader.loadClip.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MOVIE_LOADER.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#unloadClip%28%29)
