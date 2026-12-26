# fvm_pbj_float_plan_create

[Русский](FVM_PBJ_FLOAT_PLAN_CREATE.ru.md) · [PBJ plan](PBJ_FLOAT_PLAN.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

Header: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Library: flashvm. C90 / C++98; since 0.2585.

```c
FVM_Result fvm_pbj_float_plan_create(const FVM_Pbj *source,
                                    FVM_PbjFloatPlan **out,
                                    FVM_PbjFloatInfo *info);
```

Compile a live structural PBJ directory to an owned finite float plan. **source:** required borrowed immutable program from [fvm_pbj_open](FVM_PBJ_OPEN.md), valid until return. **out:** required separate writable handle storage. **info:** required separate FVM_PbjFloatInfo; input_count/output_count are exact float cell counts, operation_count is decoded command count. On success both outputs receive owned plan/values; source can immediately be released. Replace previous plan only after safely preserving and releasing it.

**Returns:** FVM_OK; FVM_INVALID_ARGUMENT for NULL arguments, missing version/output/operation, overlapping declarations or uninitialized register reads/output; FVM_UNSUPPORTED for an unsupported host/format version, type, mask, opcode, register, finite immediate or profile limit; FVM_OUT_OF_MEMORY for allocation failure. On error both outputs unchanged. No I/O, callbacks or VM roots. Synchronous, independent of other plans; shared source reads require source lifetime. Release plan with [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.md).
