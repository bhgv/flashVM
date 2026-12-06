# flash.external.ExternalInterface.available

[English](../en/flash.external.ExternalInterface.available.md)

Проверить, зарегистрирован ли обработчик контейнера у ролика SWF 8.

## Синтаксис

```actionscript
flash.external.ExternalInterface.available:Boolean
```

## Контракт

Значение true означает, что приложение зарегистрировало службу для этой версии SWF. Оно может отклонить конкретный [вызов](flash.external.ExternalInterface.call.md). DisVM необязательна.

## Доступность

Flash Player 8 · FlashVM при явной регистрации обработчика

## Пример

```actionscript
var bridge = flash.external.ExternalInterface;
trace(bridge.available);
```

[Руководство](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md)
