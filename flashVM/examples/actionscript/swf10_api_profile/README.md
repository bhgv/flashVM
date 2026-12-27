# SWF 9/10 · Native name reflection

[Русский](README.ru.md) · [API](../../../doc/AVM2_API_PROFILE.md) ·
[Source](ProfileReflectionMovie.as) · [Trace](ProfileReflectionMovie.trace.txt)

The same ABC asks about SampleDataEvent, Vector3D and Event by name,
without static references to newer classes. Catalogue 9 sees only Event;
SWF 10 with 10.0 or 10.1 selected sees all three.

Configure the build with tests and the pinned ASC source checkout using
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. In the build directory:

```sh
cmake --build . --target flashvm_tests_avm2_api_profiles
ctest -R '^flashvm_tests_avm2_api_profiles$' -V
```

Both sources, containers, every selection and both engines are checked.
Without ASC the test explicitly skips (77). No generated SWF enters Git.

APIs: ApplicationDomain.currentDomain, hasDefinition, getDefinitionByName,
ReferenceError. See [profiles](../../../doc/AVM2_API_PROFILE.md).
