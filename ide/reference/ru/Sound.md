# Sound

[English](../en/Sound.md)

Управляет экспортированным звуком или внешним MP3. Укажите MovieClip, чтобы громкость и маршрутизация относились к конкретному клипу и его звуку.

## Синтаксис

```actionscript
Sound([target:Object])
```

## Параметры

- `target` — Необязательный MovieClip, задающий звуковую библиотеку и группу воспроизведения.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Используйте звуковой символ Bell в текущем ролике и плеер с выводом PCM.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.setVolume(60);
sound.start();
```

## См. также

[Sound.attachSound](Sound.attachSound.md) · [Sound.loadSound](Sound.loadSound.md) · [Sound.start](Sound.start.md) · [Sound.stop](Sound.stop.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html)
