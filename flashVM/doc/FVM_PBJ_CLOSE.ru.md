# fvm_pbj_close

[English](FVM_PBJ_CLOSE.md) · [Декодер PBJ](PBJ_RECORDS.ru.md)

Заголовок: [flashvm/pbj.h](../include/flashvm/pbj.h). Библиотека: flashvm. C90 / C++98; с версии 0.2584.

```c
void fvm_pbj_close(FVM_Pbj *program);
```

Освободить собственную копию и каталог [fvm_pbj_open](FVM_PBJ_OPEN.ru.md). **program:** живой дескриптор во владении или NULL (ничего не делать). **Результат:** отсутствует. Все представления записей становятся недействительны. Завершить всех читателей до вызова; не вызывать повторно с освобождённым указателем. Нет обратных вызовов или I/O хоста, взаимодействия с VM/GC. Переменная дескриптора вызывающего не очищается. См. [туториал](../examples/embedding/pbj_records/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
