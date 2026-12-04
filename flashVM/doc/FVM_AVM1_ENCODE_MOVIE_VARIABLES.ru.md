# fvm_avm1_encode_movie_variables

[English](FVM_AVM1_ENCODE_MOVIE_VARIABLES.md) · [Прежняя загрузка фильмов и переменных](MOVIE_UNLOAD.ru.md#методы-http-и-переменные-временной-шкалы)

Подключите `flashvm/avm1_data.h`, `flashvm/avm1.h` и библиотеку FlashVM.
Используйте функцию в обработчике GetURL2 хоста для подготовки запроса
из данных MovieClip.

```c
FVM_Result fvm_avm1_encode_movie_variables(FVM_Context *context, FVM_Object *clip,
    const FVM_Value *url, unsigned int method, FVM_Value *out);
```

Передайте живой контекст-владелец `context`, принадлежащий ему MovieClip `clip`,
допустимую строку заданной длины `url` и доступный для записи `out`.
С [`FVM_AVM1_URL_METHOD_GET`](../include/flashvm/avm1.h#L58) результат содержит URL с полями формы перед
фрагментом. При пустой форме используется память исходного URL.
С [`FVM_AVM1_URL_METHOD_POST`](../include/flashvm/avm1.h#L60) результат содержит только байты формы.
Передайте их HTTP-поставщику как `application/x-www-form-urlencoded`.
Настольный хост применяет GET при пустом теле.

При [`FVM_OK`](../include/flashvm/flashvm.h#L44) прочитайте размер результата через [`fvm_value_string_size`](../include/flashvm/value.h#L67).
Скопируйте текст, если он нужен хосту после текущего такта. Новый текст
принадлежит контексту. Вызов копирует собственные перечислимые поля
и может запустить ActionScript при преобразовании объектов в строки.
Вызывайте из потока-владельца VM. Сохраняйте контекст и аргументы до возврата.
Функция не выполняет передачу данных.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) сообщает о неверных аргументах или методе.
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) сообщает о превышении одного МиБ формой или расширенным
URL. Ошибка выделения памяти даёт [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Ошибки преобразования
полей и бюджета исполнения передаются вызывающему. Используйте `out` после успеха.

[Объявление](../include/flashvm/avm1_data.h) · [Реализация](../src/standard/data/loadvars.cpp) · [Адаптер запроса плеера](../frontend/common/player_impl/navigation_requests.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_encode_movie_variables` | function | [include/flashvm/avm1_data.h:105](../include/flashvm/avm1_data.h#L105) |
| `FVM_AVM1_URL_METHOD_GET` | macro / define | [include/flashvm/avm1.h:58](../include/flashvm/avm1.h#L58) |
| `FVM_AVM1_URL_METHOD_POST` | macro / define | [include/flashvm/avm1.h:60](../include/flashvm/avm1.h#L60) |
| `FVM_Context` | struct | [src/core/runtime.hpp:345](../src/core/runtime.hpp#L345) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:210](../src/core/runtime.hpp#L210) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_string_size` | function | [include/flashvm/value.h:67](../include/flashvm/value.h#L67) |
<!-- source-links:end -->
