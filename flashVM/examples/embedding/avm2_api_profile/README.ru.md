# Выбор каталога имён AVM2 из C90

[English](README.md) · [API](../../../doc/AVM2_API_PROFILE.ru.md) · [Исходник](main.c)

Настройте обычную сборку FlashVM с примерами и выполните из её каталога:

```sh
cmake --build . --target flashvm_examples_embedding_avm2_api_profile_main
./flashvm_examples_embedding_avm2_api_profile_main
```

Пример выбирает 10.1 в новом контексте и читает 1001. Можно передать
auto, 9, 10.0, 10.1, 10.2, 10.3, 11.0, 23 или 24 вместе с фильмом, собранным из своих исходников:

```sh
./flashvm_examples_embedding_avm2_api_profile_main 10.3 movie.swf
```

Эффективный каталог ограничен версией SWF: при явном выборе 10.3
SWF 10 получает 10.1, SWF 12 — 10.3.

Проверяются чтение и код допуска, затем контекст уничтожается. Фильм
не исполняется и не отображается. См. [урок AS3](../../actionscript/swf10_api_profile/README.ru.md).

API: [fvm_context_set_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L75), [fvm_context_get_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L81),
[fvm_load_memory](../../../include/flashvm/flashvm.h#L90), создание и уничтожение контекста и runtime.
[API встраивания](../../../doc/EMBEDDING_API.ru.md).

Перед выбором профиля API пример задаёт AUTO для локального режима. С аргументом 23 сетевая политика действует и для старого локального фильма. [fvm_context_set_avm2_local_sandbox](../../../doc/FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.ru.md).

Параметры `24 movie.swf` выбирают предел FP24. Пример выводит 2400. [SWF35](../../../doc/SWF35_SUBSET.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_get_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:81](../../../include/flashvm/avm2_api_profile.h#L81) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:75](../../../include/flashvm/avm2_api_profile.h#L75) |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:65](../../../include/flashvm/avm2_api_profile.h#L65) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
<!-- source-links:end -->
