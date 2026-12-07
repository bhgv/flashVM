# vfs.publishObject

[English](../en/vfs.publishObject.md)

Публикует выбранные методы объекта ActionScript как типизированный модуль для парного DisVM. Объект остаётся на потоке владельца FlashVM.

## Синтаксис

```actionscript
vfs.publishObject(name:String, receiver:Object, [info:Object], ...descriptors):Boolean
```

## Параметры

- `name` — Имя модуля для партнёра под mounted/. Укажите один компонент пути.
- `receiver` — Объект, удерживаемый на время публикации. Именованные методы должны принимать объявленные аргументы и возвращать объявленные типы.
- `info` — Необязательное описание модуля перед списком описаний методов. Имена экспорта и сигнатуры в нём должны совпадать с опубликованными методами.
- `descriptors` — Передайте 1–8 описаний методов. [экспорт, метод] объявляет fn(int): int. Составное описание добавляет сигнатуру и схемы аргументов и результата. Профили graph и channel добавляют своё поле.

## Результат и поведение

Возвращает true после принятия. Повторная или неправильно описанная публикация завершается ошибкой. Ролик удерживает один опубликованный образ до замены или разрыва.

## Доступность

- Расширение FlashVM на потоке владельца ролика в плеере с локальным издателем Styx. Получатель использует парное соединение с DisVM.

## Пример

```actionscript
var receiver = new Object();
receiver.apply = function(value) { return value + 1; };
trace(vfs.publishObject("help-sample.dis", receiver, ["update", "apply"])); // true
```

## См. также

[vfs](vfs.md) · [vfs.loadModule](vfs.loadModule.md) · [vfs.resultChannel](vfs.resultChannel.md) · [vfs.moduleInfo](vfs.moduleInfo.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_PUBLISH_OBJECT.ru.md)
