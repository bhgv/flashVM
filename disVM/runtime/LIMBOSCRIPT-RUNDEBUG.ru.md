# Limboscript.rundebug

[English](LIMBOSCRIPT-RUNDEBUG.md) · [Локальная отладка в IDE](../../ide/DEBUGGER.ru.md#переходы-по-исходнику-limbo)

`rundebug: fn(image, symbols: array of byte, input, output, errors: int): string;`

Загрузите встроенный [модуль Limboscript](../module/limboscript.m). Передайте
образ Dis и соответствующий файл символов Limbo `.sbl`, каждый объёмом до
2 МиБ. Правила для номеров дескрипторов и сроков их жизни описаны в
[runstdio](LIMBOSCRIPT-RUNSTDIO.ru.md).

```limbo
grant := runner->rundebug(image, sbl, reader.fd, writer.fd, writer.fd);
```

Потомок останавливается на входе в той же DisVM. В ответе передаются
десятичный PID и приватный шестнадцатеричный ключ сеанса через пробел.
Пустой ответ означает отказ запуска. Образ и карта копируются для задачи
и отладчика. Вызов ждёт приёма запуска и возвращается, чтобы вызывающий
мог передать [команду отладки](LIMBOSCRIPT-DEBUGCMD.ru.md).
