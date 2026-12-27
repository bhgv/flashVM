# Выбор каталога имён AVM2 из C90

[English](README.md) · [API](../../../doc/AVM2_API_PROFILE.ru.md) · [Исходник](main.c)

Настройте обычную сборку FlashVM с примерами и выполните из её каталога:

```sh
cmake --build . --target flashvm_examples_embedding_avm2_api_profile_main
./flashvm_examples_embedding_avm2_api_profile_main
```

Пример выбирает 10.1 в новом контексте и читает 1001. Можно передать
auto, 9, 10.0 или 10.1 вместе с фильмом, собранным из своих исходников:

```sh
./flashvm_examples_embedding_avm2_api_profile_main 10.0 movie.swf
```

Проверяются чтение и код допуска, затем контекст уничтожается. Фильм
не исполняется и не отображается. См. [урок AS3](../../actionscript/swf10_api_profile/README.ru.md).

API: [fvm_context_set_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L30), [fvm_context_get_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L36),
[fvm_load_memory](../../../include/flashvm/flashvm.h#L90), создание и уничтожение контекста и runtime.
[API встраивания](../../../doc/EMBEDDING_API.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_get_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:36](../../../include/flashvm/avm2_api_profile.h#L36) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:30](../../../include/flashvm/avm2_api_profile.h#L30) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
<!-- source-links:end -->
