# vfs.attr

[English](../en/vfs.attr.md)

Прочитать именованные поля метаданных обычного пути в смонтированном дереве.

## Синтаксис

```actionscript
vfs.attr(path:String[, root:String = "/"]):Object
```

## Параметры

- `path` — Абсолютный путь или путь относительно рабочего каталога сессии.
- `root` — Необязательный ключ. Допустимое значение `"/"` выбирает корень монтирования данной сессии.

## Результат и ошибки

Возвращает `name`, `directory`, `mode` и беззнаковые 32-битные слова `lengthHigh` и `lengthLow`. Поле `length` точно для длин до `2⁵³−1`, для больших значений оно равно `undefined`. Вызов может ждать Styx I/O. Неверный путь, ошибка провайдера и отмена передаются вызывающему.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Для существующего небольшого файла выводит его имя и длину в байтах.

```actionscript
var info = vfs.attr("/notes.txt");
trace(info.name);
trace(info.length);
```

[vfs.stat](vfs.stat.md) · [vfs.opendir](vfs.opendir.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_OS.ru.md) · [Реализация](../../../flashVM/src/styxrpc/os_open.c)
