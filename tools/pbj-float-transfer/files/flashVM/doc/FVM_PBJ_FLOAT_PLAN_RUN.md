# fvm_pbj_float_plan_run

[Русский](FVM_PBJ_FLOAT_PLAN_RUN.ru.md) · [PBJ plan](PBJ_FLOAT_PLAN.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

Header: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Library: flashvm. C90 / C++98; since 0.2585.

```c
FVM_Result fvm_pbj_float_plan_run(const FVM_PbjFloatPlan *plan,
                                 const float *input, size_t input_count,
                                 float *output, size_t output_count);
```

Execute one sample. **plan:** required live immutable plan, borrowed. **input/input_count:** caller array of finite float cells, declaration order and selected channels R/G/B/A, exact count from info; NULL only if count is zero. **output/output_count:** writable array, exact output count 1–4, packed declaration lanes. Input may overlap output, both must remain accessible. **Returns:** FVM_OK, FVM_INVALID_ARGUMENT for NULL/incorrect arity/nonfinite inputs, FVM_ERROR for division by zero/out-of-range arithmetic. Unsupported opcode is unreachable after plan admission; defensive FVM_UNSUPPORTED if encountered. Output unchanged on errors; no allocations, callbacks, host I/O or global scratch. Parallel calls on same plan allowed with independent outputs; never destroy while readers run.
