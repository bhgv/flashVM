# Microphone.names

[English](../en/Microphone.names.md)

Читает названия разрешённых источников записи. FlashVM возвращает один элемент при разрешении и пустой массив без него.

## Синтаксис

```actionscript
names:Array
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
trace(Microphone.names.length);
```

## См. также

[Microphone](Microphone.md) · [Microphone.get](Microphone.get.md) · [Microphone.name](Microphone.name.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#names)
