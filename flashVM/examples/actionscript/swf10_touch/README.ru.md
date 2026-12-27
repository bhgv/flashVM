# Два чередующихся контакта AS3 TouchEvent

[English](README.md) · [API](../../../doc/AVM2_TOUCH_EVENT.ru.md) · [Исходник](TouchMovie.as) · [Трасса](TouchMovie.trace.txt)

Фильм создаёт два цветных Sprite, один масштабирован вдвое. Сначала
проверяются значения конструктора, рефлексия, clone и синтетические
координаты; затем устанавливаются обработчики контактов хоста.
Для теста исходников физическое устройство не требуется.

Включите тесты и укажите закреплённую копию исходников ASC через
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. В каталоге сборки:

```sh
cmake --build . --target flashvm_tests_avm2_touch
ctest -R '^flashvm_tests_avm2_touch(_swf9)?$' -V
```

Хост доставляет контакты 11 и 22 разным целям и проверяет локальные
и сценические координаты, всплытие, неизменность позиции мыши, NaN
в данных датчика и нативные входы без fallback.
SWF 9 и прежние профили имён отклоняются до исполнения. Без ASC
тест явно пропускается (77). SWF собирается во временный каталог.

API: TouchEvent, Event, Sprite, addEventListener, dispatchEvent,
updateAfterEvent, getDefinitionByName; [хост C90](../../embedding/touch_input/README.ru.md).
