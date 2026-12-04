# fvm_avm1_file_live_selections

[English](FVM_AVM1_FILE_LIVE_SELECTIONS.md) · [Руководство по службам хоста](AVM1_HOST_SERVICES.ru.md) · [Привязка файлового хоста](FVM_AVM1_SET_FILE_HOST.ru.md)

Подключите `flashvm/avm1_file_reference.h` и библиотеку FlashVM. Хост
может узнать, какие непрозрачные метки выбора ещё удерживаются FileReference
после сборки мусора. Закрывайте устаревшие дескрипторы из потока-владельца.

```c
FVM_Result fvm_avm1_file_live_selections(FVM_Context *context,
    const unsigned long *tokens, unsigned char *live, size_t count);
```

Передайте контекст с текущей привязкой файлового хоста, `count` непрозрачных
меток и массив для записи `count` байтов. При [`FVM_OK`](../include/flashvm/flashvm.h#L44) соответствующий байт
равен единице, если какой-либо FileReference текущего поколения хоста
удерживает метку. Устаревшей или нулевой метке соответствует ноль.
Массивы заимствуются и могут быть нулевыми при нулевом размере. Функция
просматривает объекты без запуска сборщика и ActionScript. Недостижимый
объект виден до окончания сборки. Вызывайте из безопасной точки
потока-владельца и сохраняйте массивы до возврата.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) сообщает об отсутствии контекста, нужных массивов
или вызове во время сборки, завершения сеанса или обработчика хоста.
Функция не освобождает нативные файлы и не изменяет выбранные файлы в VM.

[Объявление](../include/flashvm/avm1_file_reference.h) · [Реализация](../src/standard/file_reference.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_live_selections` | function | [include/flashvm/avm1_file_reference.h:121](../include/flashvm/avm1_file_reference.h#L121) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
