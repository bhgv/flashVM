# MovieClipLoader.removeListener

[English](../en/MovieClipLoader.removeListener.md)

Удаляет объект из списка уведомлений экземпляра.

## Синтаксис

```actionscript
removeListener(listener:Object):Boolean
```

## Параметры

- `listener` — Тот же объект, который был передан в addListener.

## Результат и поведение

Возвращает true, если регистрация найдена и удалена.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM рассылает события загрузки в SWF 7–8 при установленном провайдере.

## Пример

```actionscript
var loader = new MovieClipLoader();
var listener = new Object();
listener.onLoadInit = function(value) { trace(value); };
loader.addListener(listener);
trace(loader.removeListener(listener));
```

## См. также

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.addListener](MovieClipLoader.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MOVIE_LOADER.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#removeListener%28%29)
