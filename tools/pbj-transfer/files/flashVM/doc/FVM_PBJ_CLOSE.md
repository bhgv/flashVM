# fvm_pbj_close

[Русский](FVM_PBJ_CLOSE.ru.md) · [PBJ decoder](PBJ_RECORDS.md)

Header: [flashvm/pbj.h](../include/flashvm/pbj.h). Library: flashvm. C90 / C++98; since 0.2584.

```c
void fvm_pbj_close(FVM_Pbj *program);
```

Release the owned copy and directory returned by [fvm_pbj_open](FVM_PBJ_OPEN.md). **program:** owned live handle, or NULL for no operation. **Result:** none. All record views become invalid. Finish every reader before calling; do not call twice with the same freed pointer. No callbacks or host I/O, no VM/GC interaction. Does not clear the caller's handle variable. See the [tutorial](../examples/embedding/pbj_records/README.md).
