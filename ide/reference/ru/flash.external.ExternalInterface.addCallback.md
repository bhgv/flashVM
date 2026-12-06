# flash.external.ExternalInterface.addCallback

[English](../en/flash.external.ExternalInterface.addCallback.md)

Зарегистрировать вызываемую функцию ActionScript под именем интерфейса приложения.

## Синтаксис

```actionscript
flash.external.ExternalInterface.addCallback(name:String, receiver:Object, method:Function):Boolean
```

## Контракт

Передайте непустое имя экспорта, объект-получатель для this либо null и функцию. Приложение разрешает имя. При успехе метод возвращает true, а контекст удерживает получателя и функцию до замены или снятия привязки к приложению.

## Доступность

Flash Player 8 · FlashVM с разрешающим обработчиком

## Пример

```actionscript
function currentPage() {
    return "Settings";
}
var bridge = flash.external.ExternalInterface;
trace(bridge.addCallback("currentPage", null, currentPage));
```

[Руководство](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md)
