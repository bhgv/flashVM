# fvm_pbj_record_count

[English](FVM_PBJ_RECORD_COUNT.md) · [Декодер PBJ](PBJ_RECORDS.ru.md)

Заголовок: [flashvm/pbj.h](../include/flashvm/pbj.h). Библиотека: flashvm. C90 / C++98; с версии 0.2584.

```c
size_t fvm_pbj_record_count(const FVM_Pbj *program);
```

Прочитать число полных записей живой программы, возвращённой [fvm_pbj_open](FVM_PBJ_OPEN.ru.md). **program:** заимствованный неизменяемый дескриптор, действительный на протяжении вызова; NULL означает ноль. **Результат:** количество записей (не байтов и не команд). Только чтение, без выделений и блокирующего I/O; допускает параллельных читателей без уничтожения объекта. Не удерживает ссылку и не передаёт владение.

Обойти индексы с нуля до исключённого количества и прочитать каждый через [fvm_pbj_record](FVM_PBJ_RECORD.ru.md). См. [туториал](../examples/embedding/pbj_records/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../include/flashvm/pbj.h#L148) |
| `fvm_pbj_record_count` | function | [include/flashvm/pbj.h:140](../include/flashvm/pbj.h#L140) |
<!-- source-links:end -->
