# Покрытие контейнера SWF 9

[Продолжение для SWF 10–24: статус](SWF13_3D_PROGRESS.ru.md)

[English](AVM2_SWF9_TAGS.md) · [План завершения](SWF9_COMPLETION.ru.md)

Чтение SWF 9 поддерживает FWS без сжатия и CWS со сжатием zlib.
`FileAttributes.ActionScript3` выбирает путь AVM2. SWF 9 с AVM1 используют
нативную шкалу и общий [профиль совместимости SWF 1–8](SWF8_ROADMAP.ru.md).
Таблица следует [допуску тегов AVM2](../src/swf/avm2_profile.cpp).
Допуск тега и воспроизведение его содержимого имеют отдельные требования.

| Теги профиля AVM2 | Поведение и проверка |
| --- | --- |
| `FileAttributes` (69), `DoABC` (82), ранний тег с чистым ABC (72), `SymbolClass` (76) | Первый тег выбирает AS3. Блоки ABC имеют версию 46.16 и могут откладывать инициализацию скрипта. ID 0 привязывает класс документа. Положительный ID привязывает спрайт, DefineButton/2 или DefineFont2/3. [Проверки заголовка, порядка и ABC](../tests/avm2_abc.cpp) · [Привязка спрайтов](../tests/avm2_linked_symbols.cpp) · [Привязка кнопок](../tests/avm2_button.cpp) · [Привязка шрифтов](AVM2_TEXT_REFLECTION.ru.md#встроенные-шрифты-font) |
| `End` (0), `ShowFrame` (1), `SetBackgroundColor` (9), `FrameLabel` (43), `DefineSceneAndFrameLabelData` (86) | Продвижение кадров корня, метки, фон и сцены. Импортёр проверяет диапазоны кадров и границы тегов. [Сцены и исходники тестов](AVM2_SCENES_EVENTS.ru.md) |
| `PlaceObject` (4), `RemoveObject` (5), `PlaceObject2` (26), `RemoveObject2` (28), `DefineSprite` (39), `PlaceObject3` (70) | Нативные глубины, преобразования, диапазоны масок и вложенные шкалы. AVM2 допускает размещение и удаление на глубине 0. Спрайт с нулём кадров и одним заголовком можно привязать к классу AS3. У его экземпляра один пустой кадр. Поддержанные флаги размещения AVM2 исключают ClipActions. [Тест размещений](../tests/avm2_input.cpp) · [Внешняя проверка конструктора](SWF9_COMPLETION.ru.md#таймлайн-замеры-и-внешний-корпус) |
| `DefineShape`–`DefineShape4` (2, 22, 32, 83), `DefineMorphShape`, `DefineMorphShape2` (46, 84) | Общий импорт векторов и морфинга. Отрисовка зависит от конфигурации растра. [Тесты Graphics из AS3](../tests/fixtures/avm2/README.ru.md#сборка-тестов-graphics) · [Проверки морфинга](../tests/swf_morph.cpp) |
| `DefineBits`, `JPEGTables`, `DefineBitsJPEG2`, `DefineBitsJPEG3`, `DefineBitsLossless`, `DefineBitsLossless2` (6, 8, 21, 35, 20, 36) | Общий декодер растров. Для JPEG нужен соответствующий кодек. Индексированные и полноцветные lossless-изображения используют zlib. [Авторская заливка](../tests/avm2_authored_bitmap.cpp) · [Декодер](../src/swf/bitmap.cpp) |
| `DefineFont`, `DefineFontInfo`, `DefineFont2`, `DefineFontInfo2`, `DefineFont3`, `DefineFontAlignZones`, `DefineFontName` (10, 13, 48, 62, 75, 73, 88). `DefineText`, `DefineText2`, `DefineEditText`, `CSMTextSettings` (11, 33, 37, 74) | Общий импорт встроенного текста и шрифтов. Допускаются метаданные хинтинга и сглаживания. Импортёр проверяет полное имя и сведения об авторских правах из тега Flex. Отрисовка глифов, раскладка и правка зависят от сборки и доступных шрифтов. [Авторский текст](SWF_AUTHORED_TEXT.ru.md) · [Текст AS3](AVM2_TEXT_REFLECTION.ru.md) |
| `Protect`, `ProductInfo`, `DebugID`, `EnableDebugger2`, `ScriptLimits`, `Metadata` (24, 41, 63, 64, 65, 77) | Допустимые метаданные. Чтение документа проверяет распознаваемые поля. Для отладки исходников нужно отдельное подключение. [Формат метаданных](SWF_DOCUMENT_METADATA.md) |
| `DefineButtonSound` (17) | Корневая привязка звука к авторскому DefineButton2. Ввод Stage доставляет звук перехода через штатный PCM-путь. [Проверка ввода и PCM](../tests/swf_button_sound.cpp) |
| `DefineSound` (14), `StartSound` (15), `SoundStreamHead` (18), `SoundStreamBlock` (19), `SoundStreamHead2` (45) | Нативный звук таймлайна. Тест проверяет запуск, остановку и отсчёты PCM. Авторские потоки используют существующую дорожку корня и её требования к кодекам. [Проверка медиа](../tests/avm2_media.cpp) · [Формат потока](SWF_STREAM_SOUND.md) |
| `DefineVideoStream` (60), `VideoFrame` (61) | Нативный импорт встроенного видео. Тест проверяет декодированные пиксели ScreenVideo. Остальные кодеки зависят от конфигурации сборки. [Проверка медиа](../tests/avm2_media.cpp) · [Покрытие видео](AVM1_VIDEO.ru.md) |
| `SetTabIndex` (66), `DefineScalingGrid` (78) | Допущены в нативном таймлайне и профиле ресурсов. Обход Tab учитывает авторские и скриптовые индексы. [События](AVM2_SCENES_EVENTS.ru.md) |
| `DefineButton` (7), `DefineButtonCxform` (23), `DefineButton2` (34) | Авторский SimpleButton без действий AVM1 с живыми состояниями Up, Over, Down и HitTest. Цветовые преобразования RGB применяются к записям состояний старых кнопок. Ввод Stage учитывает маски и enabled. AS3 может заменять состояния и привязывать подкласс SimpleButton через SymbolClass. [Проверка кнопки](../tests/avm2_button.cpp) · [Свойства AS3](avm2-display/SimpleButton.ru.md) |
| `ImportAssets2` (71), `ExportAssets` (56) | Визуальные символы и встроенные шрифты импортируются и переэкспортируются через общий словарь SWF. `SymbolClass` связывает локальные ID импортированных спрайтов, кнопок и шрифтов с классами принимающего фильма. Экземпляры используют исходную графику и проигрывают шкалы независимо. Скрипты AVM2 внешней библиотеки остаются неактивными. Импортёр отклоняет библиотеки с действиями AVM1. [Общие библиотеки](SWF_IMPORT_ASSETS.ru.md) · [Проверка воспроизведения](../tests/swf_import_assets.cpp) |
| Кнопки с действиями AVM1, звук по имени связанного класса и прочие теги | Остаются за пределами профиля AVM2. Допуск расширяется вместе с тестами воспроизведения и времени жизни. [Нативная совместимость](SWF8_ROADMAP.ru.md) · [План завершения](SWF9_COMPLETION.ru.md) |

Для проверок ABC и API Player 9 есть отдельные разделы
[плана AVM2](AVM2_ROADMAP.ru.md). Двоичная раскладка описана в
[спецификации формата SWF](https://open-flash.github.io/mirrors/swf-spec-19.pdf).

[Отладчик ABC](AVM2_SOURCE_DEBUG.ru.md) проверяет позиции в DoABC в обоих режимах.
[Загрузка из памяти](AVM2_SWF_LOADER.ru.md) проверяет FWS, CWS и профиль с декодерами изображений.
[Тест потока Loader](../tests/avm2_loader_stream.cpp) проверяет тот же профиль
SWF после порционного чтения VFS в интерпретаторе и JIT. Поиск имени пакета
в общем домене проверяется фильмом, собранным с внешним SWC. При исполнении
экспорт для него предоставляет другой SWF.
[Сборка проверки домена](../tests/fixtures/avm2/build-loader-bytes.sh)
