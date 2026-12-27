# Inspect playback and draw a cubic path

[Русский](README.ru.md) · [API](../../../doc/AVM2_TIMELINE_PATHS.md)

Open [TimelinePathMovie.as](TimelinePathMovie.as). The first half stops
and starts two independent clips and checks the read-only local flag.
The second half adds a cubic segment through a bound Function, checks
invalid inputs without a partial append, retains the live vectors, and
draws the closed path with existing Graphics support. The shape tests use
points inside and outside the fill; see [expected trace](TimelinePathMovie.trace.txt).

With independent ASC configured, from the CMake build directory:

```sh
cmake --build . --target flashvm_tests_avm2_timeline_paths
ctest -V -R '^flashvm_tests_avm2_timeline_paths$'
```

The runner compares optimized/unoptimized ABC in SWF12/13 and seven
profiles, in interpreter and JIT. Older profiles print `hidden`. Generated
SWFs and ABCs stay in the build directory.
