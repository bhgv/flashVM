# MovieClip._name

[English](../en/MovieClip._name.md)

Имя экземпляра из таймлайна или вызова создания. Читайте его, когда нужно подписать выбранный объект или вывести его имя в журнал.

## Синтаксис

```actionscript
clip._name:String
```

## Результат и ошибки

При создании шаблона или дочернего клипа задавайте уникальное имя. Имеющаяся ссылка на экземпляр позволяет обращаться к нему и после смены отображаемого имени.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._name);
```

[MovieClip](MovieClip.md) · [MovieClip._target](MovieClip._target.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Реализация](../../../flashVM/src/standard/movieclip_factory.inc#L296) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_name)
