# Урок AS3: Save — запись снимка через явную файловую службу

[English](README.md) · [Исходник](FileReferenceSaveTutorial.as) · [Справка](../../../doc/AVM2_FILE_REFERENCE_SAVE.ru.md)

## Сборка и запуск

Детерминированный C-хост принимает данные в памяти и моделирует разрешённое назначение. Файлы пользователя не меняются. Нужен профиль player-images и закреплённые объявления ASC из [программы проверки](../../../tests/fixtures/avm2/swf10/run_asc_trace.py).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_file_save
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_file_save \
  flashVM/examples/actionscript/swf10_file_save/FileReferenceSaveTutorial.as
```

## Пошагово

1. Установите слушатели SELECT, OPEN, PROGRESS и COMPLETE до `save()`. Запишите в ByteArray четыре байта, включая NUL и FF, курсор установите на 2. Хост получает четыре байта, курсор остаётся равным 2. Правка оригинала после возврата не меняет снимок.
2. Второй запрос до завершения получает ошибку 2174. Хост явно включает FILE_CAP_SAVE в [fvm_avm1_set_file_host_ex](../../../doc/FVM_AVM1_SET_FILE_HOST_EX.ru.md) и копирует [заимствованные байты](../../../doc/FVM_AVM2_FILE_SAVE_VIEW.ru.md). События доставляются позже в потоке владельца; старый хост не получает SAVE.
3. COMPLETE начинает запись UTF-8 после демонстрации отказа в имени с путём. Хост проверяет четыре байта UTF-8, включая NUL и кириллическую букву. Следующий COMPLETE записывает разметку XML; хост проверяет точные девять байтов.
4. Последний пустой снимок принимается и сразу отменяется. Хост отклоняет запоздалые события отмены, проверяет неправильный serial, ранний OPEN, неверный SELECT, преждевременный progress и короткое завершение. Между ответами запускается GC; хост закрепляет и освобождает получателя.
5. Сравните с [ожидаемой трассой](FileReferenceSaveTutorial.trace.txt). В интерактивном приложении начинайте запись пользовательской командой, обрабатывайте I/O/security/cancel и реализуйте разрешённую запись в хосте. Тест проверяет только переносимый C API и скрипт, а не физический диалог или диск.

Тот же [нативный тестовый хост](../../../tests/avm2_file_save.cpp) запускает интерпретатор и нативный JIT с проверкой отсутствия отката JIT на интерпретатор.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:107](../../../include/flashvm/avm1_file_reference.h#L107) |
<!-- source-links:end -->
