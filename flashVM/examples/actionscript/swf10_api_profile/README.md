# SWF 9–12 · Native name reflection

[Русский](README.ru.md) · [API](../../../doc/AVM2_API_PROFILE.md) ·
[Source](ProfileReflectionMovie.as) · [Trace](ProfileReflectionMovie.trace.txt)

The same ABC asks about SampleDataEvent, Vector3D, TouchEvent,
Multitouch, MultitouchInputMode and Event by name, without static references
to newer classes. Catalogue 9 sees only Event, 10.0 also sees
SampleDataEvent and Vector3D, and 10.1 adds the touch and gesture classes.

Configure the build with tests and the pinned ASC source checkout using
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. In the build directory:

```sh
cmake --build . --target flashvm_tests_avm2_api_profiles
ctest -R '^flashvm_tests_avm2_api_profiles$' -V
```

Both sources, SWF 9–12 in FWS/CWS, all six selections and both engines
are checked. AUTO chooses 10.2 for SWF 11 and 10.3 for SWF 12; the host
may select an older catalogue. New 10.2/10.3 class implementations are
not included yet. A rejected SWF 13 or truncated CWS leaves the old root
active.
Without ASC the test explicitly skips (77). No generated SWF enters Git.

APIs: ApplicationDomain.currentDomain, hasDefinition, getDefinitionByName,
ReferenceError. See [profiles](../../../doc/AVM2_API_PROFILE.md).
