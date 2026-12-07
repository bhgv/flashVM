# Sound.setPan

[English](../en/Sound.setPan.md)

Задаёт стереобаланс влево или вправо. Настройка применяется при дальнейшем смешивании звука группы.

## Синтаксис

```actionscript
setPan(value:Number):Void
```

## Параметры

- `value` — Баланс от −100 слева до 100 справа. Ноль соответствует центру.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.setPan(25);
trace(sound.getPan());
```

## См. также

[Sound](Sound.md) · [Sound.getPan](Sound.getPan.md) · [Sound.setTransform](Sound.setTransform.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#setPan%28%29)
