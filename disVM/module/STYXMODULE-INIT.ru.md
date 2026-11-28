# Styxmodule.init

[English](STYXMODULE-INIT.md) · [Объявление](styxmodule.m#L14) · [Реализация](../limbo/styxmodule.b#L21) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
init: fn();
```

Загрузите `Styxmodule` через `Styxmodule->PATH`. Вызовите `init()` у этого экземпляра один раз перед работой с ним. Операция загружает стандартный Sys в экземпляр. Выполняйте инициализацию до передачи модуля другому процессу.

## Результат и время жизни

Вызов без аргументов, результата нет. Операции, которым нужен Sys, вызывают исключение у неинициализированного экземпляра.

## Пример

```limbo
loader := load Styxmodule Styxmodule->PATH;
loader->init();
```

[См. также](STYXMODULE-BIND.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
