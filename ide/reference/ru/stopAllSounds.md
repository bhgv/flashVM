# stopAllSounds

[English](../en/stopAllSounds.md)

Останавливает активные звуковые голоса в контексте ролика. Дальнейшие команды шкалы времени и скрипты могут запускать звуки снова.

## Синтаксис

```actionscript
stopAllSounds() : Void
```

## Доступность

- Классический Flash Player 3–8 в диапазоне справочника AVM1.
- FlashVM передаёт вызов операции остановки звука контекста. Для вывода звука и примера с клавиатурой нужны соответствующие службы хоста.

## Пример

```actionscript
var listener = new Object();
listener.onKeyDown = function() { if (Key.isDown(Key.ESCAPE)) { stopAllSounds(); } };
Key.addListener(listener);
```

## См. также

[Sound.stop](Sound.stop.md) · [Key.ESCAPE](Key.ESCAPE.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SOUND.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#stopAllSounds%28%29)
