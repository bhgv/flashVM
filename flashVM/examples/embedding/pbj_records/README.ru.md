# Просмотр границ записей PBJ из C90

[English](README.md) · [Руководство](../../../doc/PBJ_RECORDS.ru.md) · [Исходник](main.c)

Использовать нативный декодер потока Pixel Bender до будущей привязки к Shader.
Туториал формирует имя с длиной и запись версии непосредственно в памяти.
Это структурный заголовок, **не** исполняемый шейдер. Не нужен внешний файл,
GPU, SDK шрифтов или компилятор AS.

## Сборка и запуск

Из корня репозитория в существующем минимальном профиле:

```sh
mkdir -p build-pbj
(cd build-pbj && cmake ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON)
cmake --build build-pbj --target flashvm_examples_embedding_pbj_records_main
./build-pbj/flashvm_examples_embedding_pbj_records_main
```

Ожидаемый stdout: `PBJ: 2 records, first name demo`. Пример использует одну
статическую библиотеку независимо от режима исполнения VM.

## Шаги и владение

1. Записать код NAME, 16-битную длину little-endian и четыре байта имени.
   В отличие от строки C, имя с длиной не требует NUL.
2. Записать код VERSION и 32-битное значение little-endian. Сдвинуть
   байтовый курсор после заполнения полей.
3. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.ru.md) копирует эти байты и
   передаёт каталог во владение. При ошибке выход не меняется;
   диагностическое смещение обозначает отвергнутую запись.
4. [fvm_pbj_record_count](../../../doc/FVM_PBJ_RECORD_COUNT.ru.md) читает
   количество без выделения памяти; [fvm_pbj_record](../../../doc/FVM_PBJ_RECORD.ru.md)
   получает заимствованное представление первой записи. Печать с заданной
   длиной, не предполагая NUL.
5. [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.ru.md) освобождает владельца на
   каждом пути выхода после успешного открытия. Представления после этого
   использовать нельзя.

Комментарии исходника объясняют поля и пути освобождения.
[Нативная регрессия](../../../tests/pbj_records.c) проверяет неверные длины,
неизвестные коды, вложенность условий и ограничения памяти. Урок не доказывает
исполнение шейдера, работу GPU или совместимость с историческим Player.

Последняя проверка удаляет байт версии: [fvm_pbj_open_diagnostic](../../../include/flashvm/pbj.h#L88) сообщает [FVM_PBJ_OPEN_TRUNCATED](../../../include/flashvm/pbj.h#L78) на смещении 7, не публикуя объект. [API](../../../doc/FVM_PBJ_OPEN_DIAGNOSTIC.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
| `fvm_pbj_open_diagnostic` | function | [include/flashvm/pbj.h:88](../../../include/flashvm/pbj.h#L88) |
| `FVM_PBJ_OPEN_TRUNCATED` | enum constant | [include/flashvm/pbj.h:78](../../../include/flashvm/pbj.h#L78) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../../../include/flashvm/pbj.h#L148) |
| `fvm_pbj_record_count` | function | [include/flashvm/pbj.h:140](../../../include/flashvm/pbj.h#L140) |
<!-- source-links:end -->
