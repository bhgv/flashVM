# thread.run

[English](../en/thread.run.md)

Запустить именованную функцию ActionScript в отдельном системном потоке с собственным контекстом VM.

## Синтаксис

```actionscript
thread.run(functionName:String, [input:Object], [sharedChannel:Channel]):Thread
```

## Контракт

Передайте имя функции, входное значение, пригодное для снимка, и необязательный общий канал. Поток получает копию графа с сохранением поддерживаемых общих ссылок и циклов. Дескриптор позволяет дождаться завершения либо запросить отмену. В контракте описаны допустимые значения и срок жизни потока.

## Доступность

Расширение FlashVM · автономный и парный плееры · DisVM необязательна

## Пример

```actionscript
function twice(value) {
    return value * 2;
}
var work = thread.run("twice", 21);
trace(work.join());
```

[Руководство](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md)
