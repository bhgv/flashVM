# Microphone.setSilenceLevel

[English](../en/Microphone.setSilenceLevel.md)

Настраивает уведомления об изменении активности микрофона. onActivity получает true при активности и false после установленного периода тишины.

## Синтаксис

```actionscript
setSilenceLevel(silenceLevel:Number, [timeOut:Number]):Void
```

## Параметры

- `silenceLevel` — Порог 0–100 для пика блока после усиления.
- `timeOut` — Необязательный период тишины в миллисекундах. Начальное значение 2000.

## Результат и поведение

Меняет отчёт об активности. Временная шкала PCM следует за записью.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setSilenceLevel(15, 1500); trace(mic.silenceLevel); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.silenceLevel](Microphone.silenceLevel.md) · [Microphone.silenceTimeOut](Microphone.silenceTimeOut.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#setSilenceLevel%28%29)
