# fvm_ane_read_descriptor

[English](FVM_ANE_READ_DESCRIPTOR.md) · [Среда AIR](AIR_RUNTIME.ru.md#ane-container) · [Роадмап R55](AIR_COMPATIBILITY_ROADMAP.ru.md)

Прочитать исходный XML-дескриптор нативного расширения AIR до решения об импорте
реализации. Это операция проверки на стороне хоста, а не загрузчик расширений
и не собственный формат пакетов FlashVM.

## Синтаксис

```c
#include "flashvm/ane.h"

FVM_Result fvm_ane_read_descriptor(const void *archive, size_t archive_size,
    void *output, size_t capacity, size_t *written);
```

Линковка с flashvm (включая встроенный zlib). Контекст VM, флаги возможностей
и системная библиотека ZIP не нужны.

| Параметр | Назначение |
| --- | --- |
| archive | Заимствованный непрерывный буфер ANE, не NULL, действительный до возврата. |
| archive_size | Точное число байтов входа, включая каталог ZIP, конец и комментарий. |
| output | Записываемый непрерывный буфер вызывающего, не NULL. Может пересекаться с archive; завершающий ноль не добавляется. |
| capacity | Доступное число байтов output, для успеха не менее длины распакованного дескриптора. |
| written | Отдельный записываемый size_t, не NULL и не пересекается с буферами; длина дескриптора записывается только при успехе. |

## Результаты и ограничения

- [FVM_OK](../include/flashvm/flashvm.h#L44): найден ровно один регистрозависимый путь
  `META-INF/ANE/extension.xml`; байты stored или raw DEFLATE скопированы после
  проверки длины и CRC-32.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): нулевой указатель либо недостаточная ёмкость output.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): в корректно ограниченном поддерживаемом каталоге нет точного пути.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): многотомный/ZIP64 каталог или поля ZIP64 выбранной записи,
  шифрование, другой метод или неподдерживаемые флаги. Маркер ZIP64 не означает
  чтение расширенных размеров.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45): повреждённый или неоднозначный конец, ошибка каталога, повтор
  дескриптора, несовпадение локального заголовка, неправильный сжатый поток,
  ошибка CRC, пустой дескриптор или превышение бюджета.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): не удалось выделить временный буфер распаковки.

Предел дескриптора — 256 КиБ после распаковки и 512 КиБ до неё. Маркер ZIP64
в поле числа записей 65 535 не поддерживается (максимум 65 534 записи).
Комментарий ZIP32 — максимум 65 535 байтов. Проверяются границы записей
каталога; только у выбранной записи проверяются локальный заголовок,
содержимое и необязательный потоковый хвост. DEFLATE использует временный
буфер длиной результата + 1 и ограниченное состояние zlib. При ошибке оба
выхода сохраняются. Вызов синхронный, без ввода-вывода; независимые буферы
можно обрабатывать в разных нативных потоках.

Это не общая проверка ZIP, не разбор XML, проверка подписи, доверия, извлечение
файлов или проверка ABI. Никакой путь не открывается, библиотека не загружается,
файлы не создаются; прочие записи не распаковываются. Успех не означает
разрешения исполнить пакет.

## Пример

Имея байты ANE (buffer и size), выделим место для проверки и сохраним точную
длину исходного XML:

```c
unsigned char *xml = (unsigned char *)malloc(FVM_ANE_DESCRIPTOR_LIMIT);
size_t length = 0;
FVM_Result result;
if (!xml)
{
    return FVM_OUT_OF_MEMORY;
}
result = fvm_ane_read_descriptor(buffer, size, xml,
    FVM_ANE_DESCRIPTOR_LIMIT, &length);
if (result == FVM_OK)
{
    fwrite(xml, 1, length, stdout);
}
free(xml);
return result;
```

Для примера нужны stdlib.h и stdio.h. Выводимые байты — недоверенные данные,
не C-строка. Для воспроизведения на архиве, создаваемом из исходника,
соберите и запустите тест:

```sh
cmake --build build --target flashvm_tests_ane_archive
cd build
ctest -R '^flashvm_tests_ane_archive$' --output-on-failure
```

[Тест](../tests/ane_archive.c) сам строит записи ZIP и проверяет stored/DEFLATE,
потоковую запись, повторы пути, несоответствия, неверный CRC, усечение входа,
ёмкость и ограничения дескриптора. См. [реализацию](../src/capi/ane_archive.c).
[Следующий шаг: выбрать платформу из XML](FVM_ANE_SELECT_PLATFORM.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ANE_DESCRIPTOR_LIMIT` | macro / define | [include/flashvm/ane.h:13](../include/flashvm/ane.h#L13) |
| `fvm_ane_read_descriptor` | function | [include/flashvm/ane.h:32](../include/flashvm/ane.h#L32) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
