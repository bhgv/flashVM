# Импорт raw ATF (R14)

[English](GRAPHICS_ATF.md) · [Заголовок C](../include/flashvm/graphics_atf.h) · [Пример](../examples/embedding/graphics_atf/README.ru.md)

Adobe Texture Format объединяет альтернативные GPU-кодировки одной mip-цепочки.
Эталонное устройство импортирует **старый raw без номера версии**: формат 3
(непрозрачный DXT1/ETC1/PVRTC1 RGB) или 5 (DXT5, двойной ETC1 либо PVRTC1 RGBA), без внешнего декодера и GPU.
См. [конвертер Adobe DDS-to-ATF](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp)
для структуры и порядка граней, [Khronos Data Format, глава 18](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf)
для правил цвета и альфы BC. Здесь собственная реализация и фикстуры.

24-битная длина BE не включает первые шесть байтов. Следующие четыре —
флаги граней/формата, степени ширины/высоты не больше 11 и положительное
число mip не больше полной цепочки. Для каждой грани идут уровни с тремя
raw-диапазонами с длиной: DXT, PVRTC, ETC1. Проверяются все длины, включая
ненулевые пропущенные альтернативы. Предпочитается полный DXT; для тегов 3 и 5 при отсутствии DXT у любой грани/mip допускается полный ETC1. При отсутствии полной DXT и ETC1 цепочек допускается полная PVRTC1 4bpp. Представления не смешиваются. Куб квадратный; старый порядок
минус-плюс переводится в общий плюс-минус. Строки декодируются в порядке
хранения, с обрезкой до логического размера даже для 1x1 и 2x2 mip.

RGB565 разворачивается, используется детерминированная целая интерполяция
и прямой RGBA8 (DXT1 непрозрачен, включая чёрный четвёртый селектор; у BC3
альфа независима от цвета). Округление GPU может отличаться. ETC1 использует [Khronos Data Format, главу 21](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf#page=248): individual/differential, flip, два RGB-цвета, восемь таблиц, плоскости селекторов BE по столбцам и ограничение компонент; alpha=255 для тега 3. В теге 5 на грань/mip идут две полные плоскости: сначала блоки RGB, затем блоки альфы (не чередуются). Альфа — красный канал второй декодированной плоскости RGB; правила блоков работают независимо. Разметку подтверждают [конвертер Adobe](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp), [загрузка OpenFL](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/textures/Texture.hx) и [сэмплер OpenFL](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/_internal/AGALConverter.hx). Нет дополнительного выделения на целую плоскость. Выход дифференциального цвета за 0..31 отклоняется при upload до публикации. Probe проверяет только разметку и полноту выбранного представления, не содержимое блоков; это сохраняет учёт работы гостя до декодирования.
Разбор без выделения, допустим ATF-префикс большего стабильного буфера.
Загрузка создаёт одну временную копию всей целевой текстуры, читает старый
mip-хвост при необходимости, декодирует все уровни и выполняет одну
атомарную загрузку провайдера. Промежуточные подресурсы не публикуются.
Вызывающий ограничивает scratch; учёт удерживаемой памяти и токены не
меняются. После успеха выбранная MSAA-цель помечается dirty для ленивого
разворачивания цвета.

- [fvm_graphics_atf_probe](FVM_GRAPHICS_ATF_PROBE.ru.md) — метаданные и точный префикс.
- [fvm_graphics_texture_upload_atf](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.ru.md) — атомарное декодирование и upload.
- [Нативный тест](../tests/graphics_atf.c) — независимые блоки, режимы альфы, хвост mip, куб, ошибки и лимиты.

Логические DXT1/DXT5-текстуры требуют совпадающего формата ATF; обычная RGBA допускает конверсию обоих. [AS3 COMPRESSED](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md) поддерживает синхронный и ограниченный асинхронный raw ATF 3 (DXT1, полный ETC1 или полный PVRTC1). [COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md) с SWF17/FP11.4 допускает raw ATF 5 синхронно и асинхронно. Версионные кубы, JPEG XR/LZMA, разреженный стриминг, историческая приёмка и GPU-сжатое хранилище остаются открытыми. [Справочник Adobe API](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA) относит COMPRESSED_ALPHA к FP11.4/AIR 3.4 (R23), не FP11.0/SWF13; гостевой базовый допуск неизменен.

[Тест ETC1](../tests/graphics_atf_etc_fixture.inc): точные цвета всех таблиц, разбиения, куб, 1×1, выбор полного представления и откат при неверных цветах в позднем mip. [Независимый тест Mesa](../tests/graphics_atf_etc_mesa.py) сравнивает 32 непрозрачных и 32 двухплоскостных пикселя с GL_OES_compressed_ETC1_RGB8_texture. На Linux с Python 3 и Mesa EGL/GLES2 выполнить:

```sh
python3 flashVM/tests/graphics_atf_etc_mesa.py
```

[Тесты двойного ETC1](../tests/graphics_atf_etc_alpha_fixture.inc) проверяют порядок независимых плоскостей, красную альфу, строку из двух блоков, обрезку куба/mip, несовместимые токены, точный лимит и поздний откат; [тест AGAL](../tests/graphics_agal_texture_fixture.inc) повторно использует логическую DXT5-текстуру после замены BC3 на двойной ETC1. Mesa llvmpipe: 64/64 точных пикселя. Код 77 — недоступный драйвер/расширение; это программный GL-эталон, не аппаратный бэкенд FlashVM.



## PVRTC1 4bpp (старый ATF)

[Реализация C90](../src/capi/graphics_atf_pvrtc.c) следует [Khronos Data Format §24.2](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.html). Слово LE из 8 байт несёт модуляцию и два цвета RGB5/A4. Отражённый Morton поддерживает прямоугольные степени двойки; билинейная реконструкция четырёх соседних слов, обычная модуляция и punch-through, целочисленная интерполяция. Тег 3 принудительно непрозрачен; тег 5 сохраняет альфу PVRTC. Исторический профиль использует дополненные размеры минимум 8×8 с циклическими краями и обрезкой до логического mip, как PowerVR SDK. Современная трактовка padding может отличаться для неодинаковых цветов дополнения. Без дополнительного изображения или изменения лимита scratch. PVRTC1 2bpp/PVRTC2 не допускаются.

[Нативная фикстура](../tests/graphics_atf_pvrtc_fixture.inc) проверяет все селекторы, RGB/A, прямоугольный Morton, хвост цепочки, куб, приоритет DXT/ETC1/PVRTC, обрезанные данные, откат. [Необязательный тест SDK](../tests/graphics_atf_pvrtc_oracle.cpp) сравнил 387096 пикселей RGBA побайтно, на всех парах степеней двойки 1…64, 12 начальных состояниях, теги 3 и 5. Независимый эталон — неизменённый PowerVR SDK [commit eadb2b7](https://github.com/powervr-graphics/Native_SDK/tree/eadb2b7a7a5fc2432ead5ee64c6155e11764370c/framework/PVRCore/texture), только инструмент разработки; не зависимость и не часть поставки. Сборка теста (Linux LE, файлы PVRTDecompress.cpp/.h из указанного каталога SDK в /tmp/pvr):

```sh
gcc -std=c90 -IflashVM/include -c flashVM/src/capi/graphics_atf_pvrtc.c -o /tmp/pvrtc.o
g++ -std=c++14 -IflashVM/include -I/tmp/pvr flashVM/tests/graphics_atf_pvrtc_oracle.cpp     /tmp/pvr/PVRTDecompress.cpp /tmp/pvrtc.o -o /tmp/pvrtc-oracle
/tmp/pvrtc-oracle
```

Ещё один способ запустить сравнение — задать `-DFVM_PVRTC_SDK_DIR=/tmp/pvr` при конфигурировании тестов и собрать `flashvm_tests_graphics_atf_pvrtc_oracle`. C++14 нужен только для этого сравнения. Обычная сборка проверяет собственный декодер без внешнего SDK.

## Версионный raw ATF v2/v3 (нативный 2D, 0.2743)

[ATF v2 для SWF21+](AVM2_STAGE3D_ATF_V2.ru.md) подключён к гостю 0.2773. [Гостевой v3](SWF29_SUBSET.ru.md#targets) с 0.2840 требует эффективного FP18.

Нативный импорт допускает raw-теги 3 и 5 в v2/v3: маркер 255 в байте 6,
версия в 7, длина BE32 в 8 (не включает первые 12 байтов), тег, размеры
и число заявленных mip в 12..15. Длины диапазонов тоже BE32. V2 содержит
три старых варианта, v3 добавляет ETC2 RGB (8 байтов/блок) или ETC2 RGBA8
(16 байтов/блок). Четвёртый диапазон проверяется по длине даже при пропуске,
а с 0.2744 полная ETC2-цепочка декодируется при неполных DXT, ETC1 и PVRTC1. Резервные байты 3..4 нулевые. ABI не изменён.

Байт 5 может задавать фактический префикс mip: ноль — все заявленные уровни,
бит 0 — только база, иначе старшие семь бит задают число. Проверить всю
заявленную цепочку по размерам; каждый диапазон исключённого хвоста должен
иметь нулевую длину. levels/rgba_bytes описывают фактический префикс; хвост
назначения сохраняется прежней транзакцией. Разреженный/непустой
исключённый хвост не поддерживается. Неизвестные версии и новые кубы
отклоняются до подтверждения порядка граней. В SWF13 нет нового допуска:
v2/v3 требуют SWF21/29 по [документации API](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/textures/Texture.html).

Независимое подтверждение разметки: Starling Framework [80a9021](https://github.com/Gamua/Starling-Framework/tree/80a9021dcf47c6494be977c2b6d51b9448dc024a),
[AtfData.as](https://github.com/Gamua/Starling-Framework/blob/80a9021dcf47c6494be977c2b6d51b9448dc024a/starling/src/starling/textures/AtfData.as)
и фикстуры. Нативный probe/upload двух demo-mobile v2 (128×128 и 256×256,
только база; 41072 и 163964 байта) и tests/fixtures/image.atf (v3, 64×64,
семь mip, 19408 байтов) прошли. Сторонние файлы не включены.
[Оригинальный тест](../tests/graphics_atf_extended_fixture.inc) проверяет
длины BE, все обрезки, точный префикс, пустой/непустой хвост, неизвестную
версию, длину ETC2, неизменность пикселей и точный scratch.

## ETC2 RGB и EAC RGBA8 (v3, 0.2744)

[Декодер C90](../src/capi/graphics_atf_etc2.c) реализует
[Khronos Data Format, главу 22](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.html):
individual/differential используют декодирование ETC1; переполнение
конечной точки выбирает T, H или planar с отдельными правилами цвета.
Для тега 5 восьмибайтовый EAC-блок альфы перед каждым восьмибайтовым
блоком ETC2 RGB (чередуются, в отличие от двух плоскостей ETC1).
Поддержаны все восемь селекторов альфы, 16 таблиц, нулевой множитель
и ограничение компонент. Выбирается полная цепочка:
DXT > ETC1 > PVRTC1 > ETC2. Малые mip обрезаются до логических размеров,
без ещё одного буфера изображения. ETC2 RGB8A1 punch-through, EAC
R11/RG11 и прочие теги не допускаются.

[Нативная фикстура](../tests/graphics_atf_etc2_fixture.inc) проверяет
режимы, порядок альфы, строку из двух блоков, малые mip, точный
scratch и откат при поздней повреждённой длине;
[AGAL](../tests/graphics_agal_texture_fixture.inc) проверяет логический DXT5
и отказ для DXT1. [Независимый тест Mesa](../tests/graphics_atf_etc2_mesa.py)
сравнил 524288 пикселей RGBA побайтно на восьми изображениях 256×256,
все пять режимов (16346/13484/978/1036/924 блоков). Linux, GCC, Python 3
и Mesa EGL/GLES3 (llvmpipe); программный эталон, не приёмка физического GPU:

```sh
gcc -std=c90 -pedantic-errors -Wall -Wextra -Werror -IflashVM/include -fPIC -shared flashVM/src/capi/graphics_atf_etc.c flashVM/src/capi/graphics_atf_etc2.c -o /tmp/libetc2.so
python3 flashVM/tests/graphics_atf_etc2_mesa.py /tmp/libetc2.so
```

## Независимые декодированные изображения (0.2747)

Декодировать проверенный префикс в собственные неизменяемые CPU-байты через
[fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md) независимо
от устройства, в рабочем потоке при стабильном входе. Получить
[fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.ru.md), передать
владение с синхронизацией хоста, затем вызвать
[fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md)
у владельца устройства. Полная цепочка без дополнительного scratch/read;
неполная требует полную временную копию цели, с текущим хвостом каждой грани.
Освободить через [fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md).
Вход можно освободить после decode; без удержания провайдера и VM,
изображение можно загружать в разные совместимые устройства. Лимит пикселей
не включает фиксированный дескриптор, аллокатор и стек. Это основа async
гостя; мост публикации владельцем описан ниже.

[Тесты](../tests/graphics_atf_image_fixture.inc): два POSIX потока, все
допущенные кодеки, точные лимиты, чужие/истёкшие токены, хвосты куба и
время жизни входа. [Независимый mock](../tests/graphics_atf_image_provider_fixture.inc)
проверяет нулевой scratch, отсутствие/отказ чтения, отказ записи и повтор.

## 0.2752 — Нативная публикация диапазона mip

[API диапазона](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.ru.md): отдельный ATF с базой соответствующего mip публикуется во все грани, сохраняя начало и хвост. При неполном покрытии одна полная scratch-копия и чтение провайдера; при полном — нулевой scratch. Пробы MSAA mip 0 сохраняются при изменении младших mip. Не разреженный формат ATF и не гостевой стриминг.

## Фоновая очередь CPU (0.2748)

[Очередь ATF](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) создаёт один постоянный
нативный рабочий поток с лимитами 1–1024 записей и суммарного резерва байтов.
[submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.ru.md) проверяет разметку и копирует
только объявленный префикс; исходник можно немедленно изменить/удалить.
Резерв каждого запроса равен encoded_bytes + rgba_bytes и держится до
передачи или очистки отмены; фиксированные дескрипторы, стек и аллокатор
не учитываются. [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.ru.md) доставляет FIFO
результаты по ID, не ожидая декодирования; отличать статус доставки от статуса
кодека. [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.ru.md) подавляет результат,
активный кодек дорабатывает приватно. [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.ru.md)
удаляет непрочитанное и join активный поток. Переданное изображение переживает
очередь; публикация выполняется только владельцем устройства.
Один последовательный владелец, без callback, VM и GPU в потоке.

[Исполняемый пример C90](../examples/embedding/graphics_atf_queue/README.ru.md) ·
[Тест](../tests/graphics_atf_queue.c). Очередь независима от VM; с 0.2750 [гостевой мост Stage3D](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md) использует её для доставки textureReady/error владельцем. Асинхронный GPU upload остаётся открытым.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_image_decode` | function | [include/flashvm/graphics_atf.h:103](../include/flashvm/graphics_atf.h#L103) |
| `fvm_graphics_atf_image_destroy` | function | [include/flashvm/graphics_atf.h:120](../include/flashvm/graphics_atf.h#L120) |
| `fvm_graphics_atf_image_info` | function | [include/flashvm/graphics_atf.h:113](../include/flashvm/graphics_atf.h#L113) |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:60](../include/flashvm/graphics_atf.h#L60) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:83](../include/flashvm/graphics_atf.h#L83) |
| `fvm_graphics_texture_upload_atf_image` | function | [include/flashvm/graphics_atf.h:134](../include/flashvm/graphics_atf.h#L134) |
<!-- source-links:end -->
