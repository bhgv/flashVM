# fvm_ane_read_library

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.ru.md) связывает проверенную пару библиотек ANE с обработчиками хоста.

[English](FVM_ANE_READ_LIBRARY.md) · [Среда AIR](AIR_RUNTIME.ru.md#ane-library) · [Чтение дескриптора](FVM_ANE_READ_DESCRIPTOR.ru.md) · [Выбор платформы](FVM_ANE_SELECT_PLATFORM.ru.md)

[R55 · Обработчики FRE и отзыв функций](FRE_ADAPTER.ru.md).

Хост может проверить библиотеку ActionScript или нативный образ перед
решением об импорте расширения AIR. Передайте идентификатор расширения,
который ожидает приложение. FlashVM читает дескриптор из того же ANE, сверяет
ID и точное имя платформы, затем проверяет и копирует выбранную запись.
Контекст VM и установка расширения не нужны. Вызов не обращается к файловой
системе и не исполняет код.

## Синтаксис

```c
#include "flashvm/ane.h"

FVM_Result fvm_ane_read_library(const void *archive, size_t archive_size,
    FVM_ANESpan extension_id, FVM_ANESpan platform, FVM_ANELibraryKind kind,
    void *output, size_t capacity, size_t *written);
```

Свяжите хост на C89 с целью `flashvm`, которая включает верификатор AVM2
и использует встроенный zlib. Все параметры обязательны. Флагов нет.

| Параметр | Назначение |
| --- | --- |
| archive, archive_size | Непрерывный буфер ANE в формате ZIP32, не NULL, и точная длина в байтах с записью конца каталога и комментарием. |
| extension_id | Ожидаемый id из дескриптора. В data и size передайте адрес и число байтов без завершающего нуля. |
| platform | Точное имя платформы с учётом регистра в виде среза байтов. Вариант `default` запрашивается явно. Автоматического перехода на него нет. |
| kind | [FVM_ANE_ACTIONSCRIPT](../include/flashvm/ane.h#L93) выбирает `library.swf`. [FVM_ANE_NATIVE](../include/flashvm/ane.h#L94) выбирает объявленную nativeLibrary. |
| output, capacity | Записываемый буфер вызывающего, не NULL, и положительная ёмкость в байтах. Распакованная запись должна поместиться целиком. |
| written | Отдельный записываемый size_t вне всех буферов, не NULL. При успехе получает точную длину записи в байтах. |

Оба селектора чувствительны к регистру и содержат от 1 до 262 144 байтов ASCII.
Допустимы латинские буквы, цифры, точка, подчёркивание и дефис. Целые токены
`.` и `..` запрещены. Хост не передаёт путь. Входы заимствуются на время
синхронного вызова. Сохраняйте их неизменными до окончательного копирования.
Выход может пересекаться с доступным для записи архивом. В таком случае при
успехе эта часть архива перезаписывается. Копией владеет вызывающий. Нулевой
байт не добавляется. После возврата функция не удерживает ссылок. Независимые
вызовы с разными буферами допустимы в разных потоках. Обратных вызовов
и точек отмены нет.

## Выбор записи и пределы

[Читатель ZIP](../src/capi/ane_archive.c) требует ровно одну запись
`META-INF/ANE/extension.xml` и одну запись по выбранному пути
`META-INF/ANE/<platform>/<filename>`. Проверяются соответствие локальных
и центральных заголовков, непустое содержимое, CRC-32 и отсутствие пересечения
локальных записей с учётом дополнительных полей и потокового хвоста длиной
12 или 16 байтов. Поддержаны stored и raw DEFLATE. Содержимое прочих записей
не читается.

| Величина | Предел включительно |
| --- | --- |
| Число записей центрального каталога ZIP32 | 65 534. Следующее значение служит маркером ZIP64. |
| Комментарий конца ZIP и выбранный путь | По 65 535 байтов. В длину пути входят префикс и разделители. |
| Дескриптор | 512 КиБ до распаковки, 256 КиБ после неё, до 128 разных платформ в [поддерживаемом подмножестве XML](FVM_ANE_SELECT_PLATFORM.ru.md). |
| Выбранная библиотека | 65 МиБ до распаковки ([FVM_ANE_PACKED_LIMIT](../include/flashvm/ane.h#L86)), 64 МиБ после неё ([FVM_ANE_LIBRARY_LIMIT](../include/flashvm/ane.h#L85)). |
| Декодер SWF | Отдельный предел [FVM_SWF_DEFAULT_LIMIT](../include/flashvm/swf.h#L15) в 64 МиБ для объявленной длины SWF и действующие ограничения декодера. |

Сжатая длина должна помещаться в unsigned int, а распакованная — оставлять
в этом типе место ещё для одного байта. Для каждой записи DEFLATE нужны
временный буфер размером с результат плюс один байт и состояние zlib.
Распакованный дескриптор может оставаться в памяти при проверке библиотеки.
Для пути нужна его длина плюс один байт. Проверка SWF использует также
временную память декодера и AVM2. Параметр capacity ограничивает размер
копии. Общий объём рабочей памяти может быть больше.

### ActionScript

[Проверка SWF](../src/capi/ane_swf.cpp) требует поддерживаемый фильм AVM2
с хотя бы одним проверенным блоком ABC. Она использует подмножество Player
для SWF 9–43 и распознаёт заголовки AIR SWF 44, 50 и 51 только при проверке.
Для FWS, CWS и ZWS действуют правила [штатного декодера](../src/swf/parser.cpp),
включая минимальную версию SWF 13 для ZWS. Результат сохраняет исходные байты
SWF, включая внутреннее сжатие. Временный план освобождается. Фильм не
устанавливается, правила допуска хоста в среду исполнения не меняются.

### Нативный образ

Нужна запись applicationDeployment для платформы, отличной от `default`,
с именем nativeLibrary, отличным от `library.swf`. [Проверка образа](../src/capi/ane_binary.c)
сверяет байты с запрошенной целью независимо от платформы проверяющего хоста.

| Точное имя платформы | Ожидаемый образ |
| --- | --- |
| Linux-x86-64, Linux-ARM64 | ELF64 ET_DYN little-endian для x86-64 или AArch64 соответственно. |
| Windows-x86 | DLL PE32 для i386. |
| Windows-x86-64, Windows-ARM64 | DLL PE32+ для x86-64 или ARM64 соответственно. |

Для ELF допустимы System V или GNU OS ABI с нулевой версией ABI. Проверяются
границы файловых диапазонов, непустой исполняемый сегмент и одна отображённая
динамическая таблица с завершением DT_NULL. Расширенная нумерация, PT_INTERP
и флаг DF_1_PIE не поддержаны. Для PE нужны от 1 до 96 секций, исполняемая
секция с данными в файле, непересекающиеся диапазоны секций и выравнивание
в файле по степени двойки от 512 до 65 536 байтов. Выравнивание секций
должно быть степенью двойки не меньше файлового, а при значении ниже 4 096
байтов должно совпадать с ним. См. [константы форматов](../src/capi/ane_binary_private.h).

Успех не подтверждает доверие, подпись, совместимость с загрузчиком ОС
или FRE. Функция не разрешает зависимости, не проверяет экспорт символов
FRE, не вызывает инициализатор или финализатор и не регистрирует функции.

## Результаты

- [FVM_OK](../include/flashvm/flashvm.h#L44) означает, что выбранная запись скопирована полностью и written заполнен.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает нулевой указатель, неверный селектор, неизвестный
  kind, нулевую или недостаточную ёмкость. Запроса только длины нет.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает отсутствие дескриптора, несовпадение ID, отсутствие
  платформы или записи с точным путём.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) означает многотомность или маркеры ZIP64, шифрование,
  неподдерживаемые флаги или методы ZIP, неподдерживаемый SWF или отсутствие
  кода AVM2, неподходящий способ развёртывания нативного кода, неподдерживаемую
  цель, несовместимый вид образа или архитектуру.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45) означает повреждение ZIP или XML, повтор выбранных путей,
  пересечение записей, ошибку CRC, превышение длины пути или размера записей,
  ошибку структуры SWF либо повреждённые нативные заголовки или диапазоны.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает отказ выделения памяти или исчерпание бюджета
  декодера SWF.

При любой ошибке output и written сохраняются. Прежнее содержимое буфера
не относится к текущему запросу.

## Пример и проверки

Функция на C89 принимает полный ANE в памяти с тем же ID, что и у тестового
дескриптора. Для библиотеки ActionScript платформы default выделяется 1 МиБ.

```c
#include "flashvm/ane.h"
#include <stdio.h>
#include <stdlib.h>

FVM_Result inspect_library(const void *archive, size_t size)
{
    FVM_ANESpan id = {"org.flashvm.library", sizeof("org.flashvm.library") - 1};
    FVM_ANESpan target = {"default", sizeof("default") - 1};
    size_t capacity = 1024UL * 1024UL;
    size_t written = 0;
    void *bytes = malloc(capacity);
    FVM_Result result;
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_ane_read_library(archive, size, id, target,
        FVM_ANE_ACTIONSCRIPT, bytes, capacity, &written);
    if (result == FVM_OK)
    {
        printf("SWF bytes = %lu\n", (unsigned long)written);
    }
    free(bytes);
    return result;
}
```

В каталоге сборки FlashVM, настроенном с включённым FVM_BUILD_TESTS,
используйте CMake 3.10 или новее. Все выбранные тесты CTest должны пройти.

```sh
cmake --build . --target flashvm_tests_ane_library
cmake --build . --target flashvm_tests_ane_binary
ctest -R '^flashvm_tests_ane_(library(_dso)?|binary)$' --output-on-failure
```

[Тест архива](../tests/ane_library.cpp) создаёт в памяти библиотеки SWF 9,
44, 50 и 51. В поддерживаемых 64-битных сборках Linux дополнительный тест
помещает в архив собранную на месте DSO и сверяет совпадающую и несовпадающую
цели. [Тест заголовков](../tests/ane_binary.c) также принимает путь к локальной
библиотеке и затем точное имя платформы. В сборке Linux x86-64 можно выполнить
`./flashvm_tests_ane_binary ./libfvm_native_module_fixture.so Linux-x86-64`.
Проверены библиотека ELF Linux x86-64 и созданные GNU ld заголовки PE32
для Windows x86 и PE32+ для x86-64. Для ARM64 использованы синтетические
заголовки. Исполнение нативного кода в Windows или на ARM64 не проверялось.

[Реализация выбора](../src/capi/ane_library.c) · [Публичный заголовок](../include/flashvm/ane.h)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ANE_ACTIONSCRIPT` | enum constant | [include/flashvm/ane.h:93](../include/flashvm/ane.h#L93) |
| `FVM_ANE_LIBRARY_LIMIT` | macro / define | [include/flashvm/ane.h:85](../include/flashvm/ane.h#L85) |
| `FVM_ANE_NATIVE` | enum constant | [include/flashvm/ane.h:94](../include/flashvm/ane.h#L94) |
| `FVM_ANE_PACKED_LIMIT` | macro / define | [include/flashvm/ane.h:86](../include/flashvm/ane.h#L86) |
| `fvm_ane_read_library` | function | [include/flashvm/ane.h:110](../include/flashvm/ane.h#L110) |
| `FVM_ANELibraryKind` | enum | [include/flashvm/ane.h:91](../include/flashvm/ane.h#L91) |
| `FVM_ANESpan` | struct | [include/flashvm/ane.h:42](../include/flashvm/ane.h#L42) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SWF_DEFAULT_LIMIT` | macro / define | [include/flashvm/swf.h:15](../include/flashvm/swf.h#L15) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
