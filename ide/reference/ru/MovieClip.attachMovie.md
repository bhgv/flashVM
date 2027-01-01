# MovieClip.attachMovie

[English](../en/MovieClip.attachMovie.md)

Создаёт экземпляр экспортированного символа MovieClip из библиотеки SWF получателя. Несколько экземпляров могут пользоваться одним определением и иметь разные таймлайны.

## Синтаксис

```actionscript
parent.attachMovie(id:String, name:String, depth:Number, [initObject:Object]):MovieClip
```

## Параметры

- `id` — Идентификатор экспорта (linkage) из библиотеки ролика.
- `name` — Имя экземпляра в родителе. Используйте уникальную строку без символа NUL.
- `depth` — Целая глубина у этого родителя, от −16384 до 1048575 в FlashVM. Для динамической графики используйте неотрицательные глубины.
- `initObject` — Необязательный объект. Его перечислимые свойства копируются в новый клип до вызова зарегистрированного конструктора. Примитивные значения игнорируются.

## Результат и ошибки

Возвращает экземпляр после публикации и инициализации зарегистрированного класса, если он задан. Если подходящего экспортированного символа нет, возвращается undefined. Успешный вызов заменяет объект на этой глубине. Исключение из конструктора передаётся после публикации.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

В графическом редакторе создайте или импортируйте символ MovieClip и экспортируйте его с именем `Badge`. Добавьте этот сценарий кадра в содержащий ролик. При успешном размещении в Output появится `preview`.

```actionscript
var badge = _root.attachMovie("Badge", "preview", 12);
if (badge) {
    trace(badge._name);
}
```

[MovieClip](MovieClip.md) · [MovieClip.duplicateMovieClip](MovieClip.duplicateMovieClip.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Создание символа](../../MOVIECLIP-AUTHORING.ru.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Реализация](../../../flashVM/src/standard/movieclip_attachment.inc#L158) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#attachMovie%28%29)
