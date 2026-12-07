# System.security

[English](../en/System.security.md)

Предоставляет регистрацию политики XMLSocket во FlashVM для вызывающего ролика.

## Синтаксис

```actionscript
System.security
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет этот API политики XMLSocket в SWF 7–8. Для работы нужны сборка с сетью и поддерживаемый исходный контекст HTTP(S).

## Пример

```actionscript
var security = System.security;
trace(security.loadPolicyFile);
```

## См. также

[System](System.md) · [System.security.loadPolicyFile](System.security.loadPolicyFile.md) · [XMLSocket.connect](XMLSocket.connect.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/System/security.html)
