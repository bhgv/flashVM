# Styxmodule.bind

[English](STYXMODULE-BIND.md) · [Объявление](styxmodule.m#L15) · [Реализация](../limbo/styxmodule.b#L86) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
bind: fn(mount, image: string): ref Held;
```

`mount` — абсолютный путь монтирования Styx со службой живой загрузки Dis. `image` — относительный путь у провайдера с расширением `.dis` и длиной до 1024 байт UTF-8, без пустых компонентов, `.` и `..`. Используйте инициализированный загрузчик. Провайдер применит свои правила допуска.

## Результат и время жизни

Возвращает `ref Held` с каталогом точного поколения и открытым fid запроса. Используйте `held.directory` в обычном типизированном `load`. Вызов может ждать сетевого ввода-вывода. Опрос после отправки ограничен 4000 мс, отдельные операции используют сроки транспорта. Некорректный вход, недоступная служба, отклонённый запрос и ошибочный или просроченный ответ вызывают исключение. После типизированных вызовов освободите запрос через `Held.close`.

## Пример

```limbo
Held: import loader;
held := loader->bind("/peer", "catalogue.dis");
catalogue := load Catalogue held.directory;
```

[См. также](STYXMODULE-HELD-CLOSE.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
