# System

[English](../en/System.md)

Объединяет настройки плеера и безопасности в глобальном объекте. FlashVM предоставляет регистрацию политики XMLSocket через System.security.loadPolicyFile. Перед вызовом API классического плеера проверяйте наличие конкретного члена.

## Синтаксис

```actionscript
System
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет loadPolicyFile в SWF 7 и 8. Для него нужен источник политики, зарегистрированный хостом. Плеер в связке с DisVM использует тот же механизм политики.

## Пример

```actionscript
var security = System.security;
if (security.loadPolicyFile) {
    trace("XMLSocket policy API available");
}
```

## См. также

[XMLSocket](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/System.html)
