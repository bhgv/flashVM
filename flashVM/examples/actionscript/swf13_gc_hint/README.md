# Suggest a collection at an application boundary

[Русский](README.ru.md) · [API](../../../doc/AVM2_GC_HINT.md)

The [document](GCHintMovie.as) preserves a local object array across calls
with different thresholds, checks a bound Function, argument arity and
FP11.0 admission. The native part verifies actual collection versus
no-op scheduling. See the [expected trace](GCHintMovie.trace.txt).

In a build configured with the independent ASC SDK (CMake 3.10):

```sh
cmake --build . --target flashvm_tests_avm2_gc_hint
ctest -V -R '^flashvm_tests_avm2_gc_hint$'
```

The runner produces optimized and unoptimized ABC, checks SWF12/13, seven
profiles and both engines. Older profiles print `hidden`. Never commit
the compiled movie. A skipped test does not count as a pass.
