# flash.ui.Multitouch

[English](../en/flash.ui.Multitouch.md)

Статический класс FP10.1/SWF10. Хранит запрос режима ввода отдельно для каждого контекста VM и сообщает возможности, явно заявленные хостом. Не опрашивает физические устройства. Создать экземпляр класса нельзя.

## Свойства

- [inputMode](flash.ui.Multitouch.inputMode.md)
- [maxTouchPoints](flash.ui.Multitouch.maxTouchPoints.md)
- [supportsTouchEvents](flash.ui.Multitouch.supportsTouchEvents.md)
- [supportsGestureEvents](flash.ui.Multitouch.supportsGestureEvents.md)
- [supportedGestures](flash.ui.Multitouch.supportedGestures.md)

Начальное значение inputMode — gesture. Явная доставка контактов C API не меняет указатель мыши. Хост читает запрос режима перед преобразованием реальных событий; доставка жестов хоста использует общий нативный путь; supportedGestures — независимый типизированный снимок или null.

## Пример

```actionscript
import flash.ui.Multitouch;
import flash.ui.MultitouchInputMode;

if (Multitouch.supportsTouchEvents) {
    Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;
}
trace(Multitouch.maxTouchPoints);
```

[Режимы](flash.ui.MultitouchInputMode.md) · [API хоста](../../../../flashVM/doc/AVM2_MULTITOUCH.ru.md) · [Запускаемый пример](../../../../flashVM/examples/actionscript/swf10_multitouch/README.ru.md)
