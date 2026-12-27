# fvm_pbj_float_plan_destroy

[Русский](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md) · [PBJ plan](PBJ_FLOAT_PLAN.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

Header: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Library: flashvm. C90 / C++98; since 0.2585.

```c
void fvm_pbj_float_plan_destroy(FVM_PbjFloatPlan *plan);
```

Release plan from [fvm_pbj_float_plan_create](FVM_PBJ_FLOAT_PLAN_CREATE.md). **plan:** owned live handle, or NULL. **Result:** none. Wait for every reader before destroy; no double free of a released pointer. No callbacks or host I/O. Source directory is unrelated to plan lifetime and is not released by this call. Caller handle variable is not cleared.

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
