# fvm_pbj_float_plan_destroy

[English](FVM_PBJ_FLOAT_PLAN_DESTROY.md) · [План PBJ](PBJ_FLOAT_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_float/README.ru.md)

Заголовок: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Библиотека: flashvm. C90 / C++98; с версии 0.2585.

```c
void fvm_pbj_float_plan_destroy(FVM_PbjFloatPlan *plan);
```

Освободить план [fvm_pbj_float_plan_create](FVM_PBJ_FLOAT_PLAN_CREATE.ru.md). **plan:** живой дескриптор во владении или NULL. **Результат:** отсутствует. Завершить всех читателей до уничтожения; не освобождать повторно освобождённый указатель. Нет callbacks или I/O хоста. Каталог источника не связан со временем жизни плана и не освобождается этим вызовом. Переменная дескриптора не очищается.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
<!-- source-links:end -->
