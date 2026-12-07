# Sound.getTransform

[English](../en/Sound.getTransform.md)

Возвращает новый объект с четырьмя процентами стереомаршрутизации ll, lr, rl и rr.

## Синтаксис

```actionscript
getTransform():Object
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
var mix = sound.getTransform();
trace(mix.ll);
trace(mix.rr);
```

## См. также

[Sound](Sound.md) · [Sound.setTransform](Sound.setTransform.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getTransform%28%29)
