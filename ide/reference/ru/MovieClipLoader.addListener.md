# MovieClipLoader.addListener

[English](../en/MovieClipLoader.addListener.md)

Регистрирует объект для получения событий экземпляра. Установите нужные свойства-обработчики до начала операции.

## Синтаксис

```actionscript
addListener(listener:Object):Boolean
```

## Параметры

- `listener` — Объект с обработчиками событий экземпляра.

## Результат и поведение

Возвращает признак принятия регистрации. Для снятия подписки сохраните тот же объект.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM рассылает события загрузки в SWF 7–8 при установленном провайдере.

## Пример

```actionscript
var loader = new MovieClipLoader();
var listener = new Object();
listener.onLoadInit = function(value) { trace(value); };
trace(loader.addListener(listener));
```

## См. также

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.removeListener](MovieClipLoader.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MOVIE_LOADER.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#addListener%28%29)
