# fvm_ane_select_platform

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo и ExtensionInfo.load](AIR_EXTENSION_INFO.ru.md) позволяют проверить регистрацию, прочитать метаданные и запустить расширение. Для переводов выбирается первая непустая запись XML в порядке документа.

[English](FVM_ANE_SELECT_PLATFORM.md) · [Чтение дескриптора ANE](FVM_ANE_READ_DESCRIPTOR.ru.md) · [Среда AIR](AIR_RUNTIME.ru.md#ane-metadata)

[R55 · Библиотеки ANE для выбранной платформы](FVM_ANE_READ_LIBRARY.ru.md).

Проверить метаданные нативного расширения AIR без зависимости от управляемых
XML-объектов ActionScript. Адаптер может читать исходный дескриптор ещё до
создания VM. Этот ограниченный читатель не является общим XML-парсером
и не изменяет собственный ABI модулей FlashVM.

## Синтаксис

```c
#include "flashvm/ane.h"

FVM_Result fvm_ane_select_platform(const char *xml, size_t size,
    const char *platform, size_t platform_size, FVM_ANEInfo *info);
```

Линковка с flashvm. Контекст, файлы, нативный модуль и разрешения не требуются.

| Параметр | Назначение |
| --- | --- |
| xml | Ненулевой заимствованный буфер UTF-8 дескриптора расширения AIR. |
| size | Точное число байтов без завершающего нуля C-строки. От 1 до 256 КиБ. |
| platform | Ненулевое точное имя платформы с учётом регистра. default запрашивается явно. |
| platform_size | Положительная длина имени до 256 КиБ; переносимый токен ASCII. |
| info | Отдельный записываемый [FVM_ANEInfo](../include/flashvm/ane.h#L60); установить struct_size равным sizeof([FVM_ANEInfo](../include/flashvm/ane.h#L60)). Не пересекается со входами. |

При успехе выход содержит namespace_version (числовой суффикс пространства
имён), id, version (versionNumber), точное имя platform, deployment
([FVM_ANE_APPLICATION](../include/flashvm/ane.h#L53) или [FVM_ANE_DEVICE](../include/flashvm/ane.h#L54)) и необязательные native_library,
initializer, finalizer. Каждый [FVM_ANESpan](../include/flashvm/ane.h#L42) заимствует байты исходного XML:
data не завершается нулём, size в байтах. У отсутствующего поля — NULL и ноль.
Пока используются срезы, исходный буфер XML должен оставаться живым и неизменным.
API не выделяет память и не удерживает буфер.

## Поддерживаемое подмножество дескрипторов

- UTF-8 XML 1.0, необязательный BOM и XML-декларация без кодировки или с явно
  поддерживаемой UTF-8, пробелы XML и комментарии.
- Корень extension с пространством имён по умолчанию
  `http://ns.adobe.com/air/extension/` и десятичными компонентами версии.
  Версия возвращается текстом, не принимается за ABI среды.
- Ровно по одному непустому id, versionNumber с десятичными компонентами
  и непустому списку platforms. До 128 разных точных имён. Необязательные name,
  description и copyright как литерал или записи text xml:lang.
- Одна запись applicationDeployment или пустая deviceDeployment на платформу.
  В applicationDeployment поддержаны уникальные необязательные nativeLibrary,
  initializer и finalizer. У default только ActionScript, нативные поля запрещены.
- Имена, идентификаторы, имена библиотек, инициализаторы и финализаторы
  ограничены буквами A–Z/a–z, цифрами, точкой, подчёркиванием и дефисом;
  целые токены "." и ".." запрещены. Исключаются разделители, синтаксис
  диска Windows и абсолютные пути. Это не проверка допустимости имени
  или символа в конкретной ОС.
- Ссылки на сущности (включая предопределённые), CDATA, DTD, внешние ресурсы,
  собственные префиксы пространств имён, неизвестные элементы и
  неподдерживаемые атрибуты отвергаются. Нет нормализации Unicode или
  подстановки сущностей. Отображаемый текст может быть простым UTF-8.
  Более сложным дескрипторам может потребоваться дальнейшее расширение.

Проверяется вся поддерживаемая структура, включая невыбранные платформы.
Дубликаты отвергаются даже при единственной записи запрошенного имени.
Нет автоматического выбора платформы/default, поиска, линковки или исполнения
библиотеки. Доверие, подпись, архитектура и ABI не определяются.

## Результаты

[FVM_OK](../include/flashvm/flashvm.h#L44): выбрана точная запрошенная платформа. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): в корректном
поддерживаемом дескрипторе нет точного совпадения. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47):
ошибка указателей, struct_size, длины или токена выбора. [FVM_ERROR](../include/flashvm/flashvm.h#L45):
повреждённая или неподдерживаемая структура, повтор, неверный UTF-8 либо
бюджет дескриптора/числа платформ. Любой отказ сохраняет весь выход.
Вызовы синхронные, независимые буферы можно проверять в разных потоках.

## Пример

Получив xml и size по [fvm_ane_read_descriptor](FVM_ANE_READ_DESCRIPTOR.ru.md),
хост запрашивает только метаданные:

```c
FVM_ANEInfo info = {0};
FVM_Result result;
info.struct_size = sizeof(info);
result = fvm_ane_select_platform((const char *)xml, size,
    "Windows-x86-64", sizeof("Windows-x86-64") - 1, &info);
if (result == FVM_OK)
{
    fwrite(info.id.data, 1, info.id.size, stdout);
    if (info.native_library.data)
    {
        fwrite(info.native_library.data, 1, info.native_library.size, stdout);
    }
}
```

Подключите stdio.h для вывода. Имя платформы — запрос, а не текущая архитектура.
Приложение может отдельно запросить default, если это политика хоста;
нативный загрузчик не должен запускать библиотеку только потому, что здесь
получено её имя.

Собственные образцы из исходников [ane_metadata.c](../tests/ane_metadata.c)
и [ane_archive.c](../tests/ane_archive.c) проверяют выбор, повреждённые
невыбранные записи, повторы имён, все усечённые префиксы образца, границу
числа платформ и путь от архива к метаданным. Запуск:

```sh
cmake --build build --target flashvm_tests_ane_metadata
cmake --build build --target flashvm_tests_ane_archive
cd build
ctest -R '^flashvm_tests_ane_(metadata|archive)$' --output-on-failure
```

Описание формата: [Adobe AIR Building Applications, native extensions](https://help.adobe.com/en_US/air/build/air_buildingapps.pdf).
Реализация: [метаданные](../src/capi/ane_metadata.c), [строгое подмножество XML](../src/capi/ane_xml.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ANE_APPLICATION` | enum constant | [include/flashvm/ane.h:53](../include/flashvm/ane.h#L53) |
| `FVM_ANE_DEVICE` | enum constant | [include/flashvm/ane.h:54](../include/flashvm/ane.h#L54) |
| `fvm_ane_read_descriptor` | function | [include/flashvm/ane.h:32](../include/flashvm/ane.h#L32) |
| `fvm_ane_select_platform` | function | [include/flashvm/ane.h:82](../include/flashvm/ane.h#L82) |
| `FVM_ANEInfo` | struct | [include/flashvm/ane.h:60](../include/flashvm/ane.h#L60) |
| `FVM_ANESpan` | struct | [include/flashvm/ane.h:42](../include/flashvm/ane.h#L42) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
