# Select an AVM2 name catalogue in C90

[Русский](README.ru.md) · [API](../../../doc/AVM2_API_PROFILE.md) · [Source](main.c)

Configure ordinary FlashVM with examples enabled. In its build directory:

```sh
cmake --build . --target flashvm_examples_embedding_avm2_api_profile_main
./flashvm_examples_embedding_avm2_api_profile_main
```

The example selects 10.1 in a fresh context and reads back 1001.
Optionally pass auto, 9, 10.0, 10.1, 10.2, 10.3, 11.0, 23 or 24 and a movie built from your source:

```sh
./flashvm_examples_embedding_avm2_api_profile_main 10.3 movie.swf
```

Requesting 10.3 does not upgrade the movie: SWF 10 remains capped at
10.1, and SWF 12 can use catalogue 10.3. SWF 13 admits the initial 11.0 catalogue.

It checks file reads and admission status, then destroys the context.
It does not execute or display the movie. See [AS3 tutorial](../../actionscript/swf10_api_profile/README.md).

APIs: [fvm_context_set_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L74), [fvm_context_get_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L80),
[fvm_load_memory](../../../include/flashvm/flashvm.h#L90), context and runtime creation/destruction.
[Embedding API](../../../doc/EMBEDDING_API.md).

The example selects AUTO for the local sandbox before choosing an API profile. With argument 23 it uses the network policy even for an older local movie. [fvm_context_set_avm2_local_sandbox](../../../doc/FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.md).

Use `24 movie.swf` for the FP24 ceiling. The example prints 2400 for that selection. [SWF35](../../../doc/SWF35_SUBSET.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_get_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:80](../../../include/flashvm/avm2_api_profile.h#L80) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:74](../../../include/flashvm/avm2_api_profile.h#L74) |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:64](../../../include/flashvm/avm2_api_profile.h#L64) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
<!-- source-links:end -->
