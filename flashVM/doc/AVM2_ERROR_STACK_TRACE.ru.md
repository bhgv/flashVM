# Error.getStackTrace

[English](AVM2_ERROR_STACK_TRACE.md) · [Библиотека SWF 9](SWF9_COMPLETION.ru.md#проверенные-члены-api-player-9)

`Error.getStackTrace():String` выдаёт сохранённый стек исключения в
отладочной версии плеера. FlashVM поддерживает поведение выпуска
Flash Player 9. Нативный экземпляр Error возвращает `null`.
Прямой вызов и вызов связанного метода дают одинаковый результат
в интерпретаторе и JIT.

У метода нет параметров. При передаче лишних аргументов через связанный
метод поднимается ArgumentError #1063. Вызов выполняется в потоке владельца,
возвращает скаляр и сохраняет сообщение и код ошибки. Ввод-вывод отсутствует.
Сохранение и оформление стека в формате отладочного плеера Adobe остаётся в плане.

### Шаблоны сообщений Error

`Error.getErrorMessage(id:int)` возвращает английский шаблон ядра AVMplus
с префиксом `Error #id`. Для номера вне включённой таблицы возвращается
префикс. `Error.throwError(type:Class, id:uint, ...values)` заполняет
нумерованные позиции шаблона, создаёт экземпляр указанного класса с
сообщением и номером и выбрасывает его. Для отсутствующего параметра
подставляется пустая строка.
[Реализация](../src/avm2/error_messages.cpp) · [Таблица](../external/avmplus_errors/README.md)

```actionscript
try
{
    flash.utils.getDefinitionByName("demo.Missing");
}
catch (error:ReferenceError)
{
    trace(error.errorID);          // 1065
    trace(error.getStackTrace());   // null
}
```

`getDefinitionByName` ищет в видимых доменах приложения. Сообщение при
отсутствии открытого определения содержит его короткое имя. Тест библиотеки
проверяет вызов через `Function`, число аргументов и код ошибки в дополнение
к независимой проверке типизированных перехватов. [Нативный вызов](../src/avm2/host_bindings.cpp) ·
[Поиск определения](../src/avm2/reflection.cpp) ·
[Тест библиотеки](../tests/fixtures/avm2/demo/Player9LibraryMovie.as) ·
[Сборка эталонов](SWF9_COMPLETION.ru.md#эталонные-исходники-в-swf-9)
