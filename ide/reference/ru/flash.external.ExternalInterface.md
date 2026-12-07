# flash.external.ExternalInterface

[English](../en/flash.external.ExternalInterface.md)

Статический объект для обмена именованными вызовами с контейнером SWF. Проверьте available, затем вызовите операцию контейнера или опубликуйте обработчик для вызова из контейнера.

## Синтаксис

```actionscript
flash.external.ExternalInterface
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM поддерживает зарегистрированный мост контейнера в SWF 8. В обоих режимах плеера мост предоставляет хост. DisVM сам по себе не предоставляет браузерный мост.

## Пример

```actionscript
var bridge = flash.external.ExternalInterface;
trace(bridge.available);
```

## См. также

[flash.external.ExternalInterface.available](flash.external.ExternalInterface.available.md) · [flash.external.ExternalInterface.call](flash.external.ExternalInterface.call.md) · [flash.external.ExternalInterface.addCallback](flash.external.ExternalInterface.addCallback.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/external/ExternalInterface.html)
