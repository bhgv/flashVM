# file.moduleInfo()

[English](STYX_RPC_FILE_MODULEINFO.md) · [Реализация](../src/styxrpc/module_info.c#L274) · [Обзор](STYX_RPC_MODULE_INFO.ru.md)

## Синтаксис и параметры

```actionscript
file.moduleInfo()
```

`file` — открытый дескриптор [VFS Styx](STYX_RPC_OS.ru.md). Передайте открытый для чтения `.dis` или `.module-info` либо дескриптор смонтированного каталога модуля Dis. Метод вызывается без аргументов. Для файла он проверяет длину и читает завершающий блок и описание по смещениям. Источник должен оставаться неизменным во время операции.

## Результат и ошибки

Возвращает новый Object с `name`, `source` и [symbol](STYX_RPC_INFO_SYMBOL.ru.md) либо `undefined` для образа или модуля без метаданных. Неподходящий дескриптор или аргумент дают ошибку проверки. Повреждение данных и отмена чтения вызывают исключение.

## Время жизни и ожидание

Используется ввод-вывод по смещениям. Позиция скриптового курсора сохраняется. Вызов может ждать ответа узла и учитывает отмену [задачи asinc](ASINC_VFS.ru.md). При отмене нативный дескриптор обычного файла освобождается. Закройте скриптовый дескриптор через `close()`. Ранее полученный снимок остаётся доступен.

## Пример

```actionscript
var file = vfs.open("/catalogue.dis");
var info = file.moduleInfo();
var closed = file.close();
```

[Декларация модуля из примера](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m) · [Полный пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
