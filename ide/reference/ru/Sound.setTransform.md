# Sound.setTransform

[English](../en/Sound.setTransform.md)

Задаёт стереоматрицу маршрутизации в процентах. Микшер применяет её вместе с настройкой громкости.

## Синтаксис

```actionscript
setTransform(transformObject:Object):Void
```

## Параметры

- `transformObject` — Объект с собственными полями ll для маршрута слева налево, lr из правого входа в левый выход, rl из левого входа в правый выход и rr справа направо.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
var routing = sound.getTransform();
routing.ll = 0;
routing.lr = 100;
routing.rl = 100;
routing.rr = 0;
sound.setTransform(routing);
```

## См. также

[Sound](Sound.md) · [Sound.getTransform](Sound.getTransform.md) · [Sound.setVolume](Sound.setVolume.md) · [Sound.setPan](Sound.setPan.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#setTransform%28%29)
