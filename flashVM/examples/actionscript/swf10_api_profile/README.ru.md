# SWF 9/10 · Рефлексия нативных имён

[English](README.md) · [API](../../../doc/AVM2_API_PROFILE.ru.md) ·
[Исходник](ProfileReflectionMovie.as) · [Трасса](ProfileReflectionMovie.trace.txt)

Один ABC запрашивает SampleDataEvent, Vector3D, TouchEvent,
Multitouch, MultitouchInputMode и Event по полным именам. Статических
ссылок на поздние классы нет. Каталог 9 видит только Event, 10.0 — первые
два и Event, 10.1 — также классы касаний и жестов.

Настройте сборку с тестами и закреплённой копией исходников ASC через
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. В каталоге сборки:

```sh
cmake --build . --target flashvm_tests_avm2_api_profiles
ctest -R '^flashvm_tests_avm2_api_profiles$' -V
```

Проверяются оба исходника, два контейнера, все профили и оба движка.
Без ASC тест явно пропускается (77). Собранные SWF не добавляются в Git.

API: ApplicationDomain.currentDomain, hasDefinition, getDefinitionByName,
ReferenceError. См. [профили](../../../doc/AVM2_API_PROFILE.ru.md).
