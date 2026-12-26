# fvm_pbj_float_plan_destroy

[Русский](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md) · [PBJ plan](PBJ_FLOAT_PLAN.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

Header: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Library: flashvm. C90 / C++98; since 0.2585.

```c
void fvm_pbj_float_plan_destroy(FVM_PbjFloatPlan *plan);
```

Release plan from [fvm_pbj_float_plan_create](FVM_PBJ_FLOAT_PLAN_CREATE.md). **plan:** owned live handle, or NULL. **Result:** none. Wait for every reader before destroy; no double free of a released pointer. No callbacks or host I/O. Source directory is unrelated to plan lifetime and is not released by this call. Caller handle variable is not cleared.
