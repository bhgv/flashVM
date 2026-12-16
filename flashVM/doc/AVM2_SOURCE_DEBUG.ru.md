# Отладка ABC в SWF 9

[English](AVM2_SOURCE_DEBUG.md) · [План завершения SWF 9](SWF9_COMPLETION.ru.md)

Проверенный план ABC хранит байтовые смещения и позиции из `debugfile`
и `debugline`. Интерпретатор и JIT публикуют одинаковые позиции перед
исполнением размеченных инструкций. Активный кадр предоставляет аргументы,
регистры и байткод. Для JIT также доступна область машинного кода. Отчёт о
сбое копирует позиции метода с исключением и приостановленных вызывающих
кадров. [Реализация кадра](../src/avm2/debug_frame.cpp) ·
[API кадров](../include/flashvm/debug.h)

[API точек ABC](../include/flashvm/source_debug.h) принимает точное имя из
`debugfile` и номер строки от единицы в потоке-владельце контекста.
Вызов копирует имя и ставит или снимает точку независимо от текущего
фильма. Нулевой номер строки, пустой путь, неверный контекст или флаг
дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Ошибка выделения памяти даёт
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Обработчик вызывается на границе инструкции с
удерживаемыми корнями. Возвращаемая позиция заимствует имя до выхода
из кадра. Для ABC идентификатор модуля равен нулю, текст строки
недоступен. Путь сохраняется в форме, записанной компилятором, включая
разделители Flex. [Обработка точек](../src/jit/breakpoint.cpp)

Debug в Dis IDE собирает скалярный буфер AS3 в SWF 9 с позициями
исходника. Изолированный гость сопоставляет встроенные позиции
`editor.as3` с модулем 1 сохранённого снимка редактора. Он использует
текущий режим исполнения и поддерживает условные точки, шаг в вызов и шаг
через вызов. Условия читают именованные регистры и открытые поля,
хранящиеся прямо в объектах ABC. Аксессоры недоступны при вычислении условий.
Условие с `$return` проверяет фактический результат размеченной команды
возврата ABC после приведения типа и до выхода из кадра.
[API условий](FVM_DEBUG_SET_ABC_SOURCE_CONDITION.ru.md) · [Вход компилятора](../../disVM/compiler/engine.c) ·
[Нативный гость](../src/core/movie_debug/player_preview_debug_run.cpp)

[Исходники тестов](../tests/fixtures/avm2/README.ru.md#loader-из-памяти-и-отладка-исходников)
проверяют конструктор, вложенный вызов и исключение Flex. Фильм Coco/R
проверяет остановки при возврате к условию цикла. Тот же тест открывает
фильм через гостевой вход IDE и сверяет модуль и строку остановки с ложным
условием на одной строке и истинным на другой. Проверка Flex также
проверяет отклонение неверной замены условия и остановки по локальным
переменным и `$return`.
Команда `flashvm_tests_avm2_source_debug --conditions DebugMovie.swf`
проверяет условия в обоих режимах без запуска гостя предпросмотра.
[Проверка воспроизведения](../tests/avm2_source_debug.cpp)

ABC из Flex может содержать имена локальных регистров в `debug`.
Во время остановки [fvm_crash_local](../include/flashvm/crash.h#L107)
читает имена и значения в текущем и приостановленных вызывающих кадрах.
[fvm_debug_register_name](../include/flashvm/source_debug.h#L93) находит имя
регистра по смещению команды. Имена заимствуются на время остановки.
Нативные сборки AS3 Debug могут записывать имена локальных переменных
вместе с именами файлов и строками.
[Имена регистров](../src/avm2/debug_frame.cpp) · [Проверка вложенного вызова](../tests/avm2_source_debug.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_crash_local` | function | [include/flashvm/crash.h:107](../include/flashvm/crash.h#L107) |
| `fvm_debug_register_name` | function | [include/flashvm/source_debug.h:93](../include/flashvm/source_debug.h#L93) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
