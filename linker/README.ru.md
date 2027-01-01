# Линкер SWL 0.3.57

[Сборка AIR SWF 44, 50 и 51](swl_link_abc_movie_ex.ru.md).

[Явный выбор версии SWF9–43 и формата FWS/CWS/ZWS](swl_link_abc_movie_ex.ru.md).

[Кодирование FWS13..17 в ZWS с ограниченным LZMA1](swl_encode_zws.ru.md).

[Упаковка ABC в SWF 9](swl_abc.ru.md).

[Упаковка блоков ABC в SWF 9](swl_link_abc_movie.ru.md) выдаёт FWS или CWS с классом документа.
[Привязка ABC к таймлайну SWLP1](swl_link_abc_scene.ru.md) собирает документ с авторскими кадрами и ресурсами.
[Точная версия SWLP1 и выходного SWC-проекта](swl_link_abc_scene_ex.ru.md), включая ZWS.

[Чтение SWC](swl_read_swc.ru.md) и [связывание кода и ресурсов с проектом SWF 9](swl_link_swc_project.ru.md).
[Отбор достижимых блоков SWC](swl_link_swc_reachable.ru.md) по фиксированным
именам пакетов и привязкам ресурсов.
[Чтение сигнатуры класса SWC](swl_swc_class.ru.md) при связывании исходного производного класса.

Рабочий независимый C99-компонент. FIR компилируется в `.swo`, SWL связывает
объекты и библиотеки `.swa` в SWF8. По умолчанию SWL пишет CWS. Первые
восемь байтов содержат сигнатуру, версию и длину после распаковки.
Остальная часть файла представляет собой один поток zlib. Ключ `--uncompressed`
записывает FWS.
Инициализаторы выполняются по порядку входов и членов библиотеки. Имена модулей
должны быть уникальны; их локальные SSA-хранилища имеют префикс модуля.
Библиотеки включаются целиком: поиска по путям и ленивого разрешения функций нет.
Межмодульные вызовы FIR, imports/exports функций пока отсутствуют.

[Цель NC64](nc64/swl_link_nc64.ru.md) линкует нативные модули Dis. Она
собирается отдельно с явно заданным SDK FIR.

В репозитории SWL собирает те же
[исходники zlib](../flashVM/external/zlib/CMakeLists.txt), что и FlashVM.
Для вынесенной сборки передайте путь к исходникам в `-DSWL_ZLIB_ROOT=/путь/к/external/zlib`.
Кодировщик ZWS использует [исходники LZMA SDK](../flashVM/external/lzma/README.ru.md);
для вынесенной сборки укажите также `-DSWL_LZMA_ROOT=/путь/к/external/lzma`.

```sh
mkdir -p build/linker
(cd build/linker && cmake ../../linker)
cmake --build build/linker
(cd build/linker && ctest --output-on-failure)
build/fir1/fir1 object input.fir input.swo
build/linker/swl archive library.swa first.swo second.swo
build/linker/swl link movie.swf library.swa third.swo
build/linker/swl link plain.swf --uncompressed library.swa third.swo
build/linker/swl --help
```

API: [include/swl.h](include/swl.h). `swl_create`/`swl_destroy` управляют контекстом;
`swl_add_object`/`swl_add_archive` копируют и проверяют вход, `swl_emit` вызывает
переданный callback вывода после полной сборки.
[`swl_emit_uncompressed`](swl_emit_uncompressed.ru.md) использует тот же API для FWS.
`swl_archive` создаёт библиотеку.
Библиотека не печатает сообщения, не открывает пути и не завершает процесс.
Неудачное добавление откатывается; контекст можно использовать дальше.
Разные контексты независимы, один контекст нельзя менять одновременно.
По умолчанию отвергаются требования FlashVM; разрешить их можно через
`SwlOptions.allow_flashvm_extensions` или `--extensions`.

[Сборка подготовленной сцены в памяти](swl_link_scene.ru.md) принимает план SWLP1. DesktopIDE использует API для Test, Debug и Export. [Собрать согласованный SWD для сцены](swl_build_swd.ru.md).

[Форматы](FORMAT.ru.md). Стандарт C99; нет зависимостей от FIR, Coco/R или VM.
Для отделённой копии сохраните корневую MIT LICENSE. Коды CLI: 0 успех,
1 ошибка входа/связывания/записи, 2 неверные аргументы. Входы и выход ограничены
64 MiB. Одна сборка принимает до 4096 объектов кода, для которых память выделяется
по мере добавления. Отдельные пределы составляют 1024 ресурса и 1024 события.
Ошибка проверки сохраняет исходный выходной файл. Ошибка записи может оставить
файл записанным частично.

[Ресурсы SVG, изображения и звук](ASSETS.ru.md).

[Проверка и ограничения](TESTING.ru.md).

Исходники C99 оформлены с отступом 4 пробела, раскрытыми блоками и явными
секциями обработки ошибок. Локальная [.clang-format](.clang-format) сохраняется
при отделении проекта. Генерируемый Coco/R и внешние библиотеки не форматируются.

[Сборка для своей и другой ОС/CPU](../BUILDING.ru.md).

[Проверка объектов и библиотек](INSPECTION.ru.md).

Параметры сцены доступны и в консоли:

```sh
build/linker/swl link movie.swf --size 640 480 --fps 30 library.swa
build/linker/swl inspect library.swa
```

Размер каждой оси — 1..3276 пикселей; частота — целое число 1..255 кадров/с.
По умолчанию 550×400 и 12 кадров/с. Опции допустимы до и после входов;
при повторении параметра сцены действует последнее значение. Неверное или
пропущенное значение возвращает код 2 до открытия файлов. Операнды ресурсов
не интерпретируются как опции: файл с именем `--extensions` не разрешает
расширения FlashVM. Для C API по-прежнему используется `SwlOptions`.

[Пример просмотра из C](examples/inspect/README.ru.md).

[Каталог примеров](examples/README.ru.md).

Standard AVM1 BitXor (0x62) is accepted alongside BitAnd/BitOr for signed32 FIR output; SWO1/SWF8 formats are unchanged. Стандартный BitXor принимается без изменения форматов.

SWL 0.3.14 accepts standard AVM1 Not (0x12) for strict FIR bool.not. SWO1/SWF8 formats are unchanged; validation preserves exact action bytes. / Стандартный Not принимается без изменения форматов; байты действий сохраняются.

SWL 0.3.15 принимает обычный AVM1 Modulo (0x3f) для [проверенного остатка FIR int32](../fir/v1/doc/SWF_INT_DIVMOD.ru.md). Байты object/archive и проверки записей/переходов сохраняются; SWO1/SWF8 и extension flags не меняются.
