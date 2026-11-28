# Vfsnative.moduledeclaration

[English](VFSNATIVE-MODULEDECLARATION.md) · [Объявление](vfsnative.m#L174) · [Реализация](../runtime/vfs/module_info.c#L80) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
moduledeclaration: fn(info: array of byte): (string, string);
```

`info` содержит один блок описания из локального anchor, смонтированной DisVM или совместимого провайдера C. Сохраните массив неизменным, пока нативная функция копирует и проверяет его. Перед вызовом загрузите `Vfsnative`.

## Результат и время жизни

Возвращает `(name, source)` с полной открытой декларацией Limbo. При nil, превышении размера или повреждении возвращается `(nil, nil)`. Чтение использует локальную память без обмена с узлом. Строки сохраняются после освобождения входного массива и исходного модуля.

## Пример

```limbo
(name, source) := natives->moduledeclaration(info);
```

[См. также](VFSNATIVE-MODULESYMBOL.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
