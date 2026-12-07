# Sound.loadSound

[English](../en/Sound.loadSound.md)

Ставит в очередь запрос MP3. Потоковое воспроизведение может начаться после получения данных для декодирования. При непотоковой загрузке запуск выполняется явно.

## Синтаксис

```actionscript
loadSound(url:String, isStreaming:Boolean):Void
```

## Параметры

- `url` — Путь или адрес, разрешаемый провайдером относительно ролика.
- `isStreaming` — True включает автоматическое потоковое воспроизведение. False загружает ресурс для последующего start.

## Результат и поведение

onLoad сообщает об успехе или ошибке принятого запроса. Новый принятый запрос заменяет старый.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM использует микшер звуковых символов и декодер внешнего MP3. Вывод и сетевая загрузка зависят от хоста.

## Пример

Положите bell.mp3 рядом с роликом и запустите плеер с загрузкой ресурсов.

```actionscript
var sound = new Sound();
sound.onLoad = function(ready) { if (ready) { sound.start(); } };
sound.loadSound("bell.mp3", false);
```

## См. также

[Sound](Sound.md) · [Sound.getBytesLoaded](Sound.getBytesLoaded.md) · [Sound.getBytesTotal](Sound.getBytesTotal.md) · [Sound.start](Sound.start.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#loadSound%28%29)
