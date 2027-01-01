# fvm_fre_extension_open_ane

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo и ExtensionInfo.load](AIR_EXTENSION_INFO.ru.md) позволяют проверить регистрацию, прочитать метаданные и запустить расширение. Для переводов выбирается первая непустая запись XML в порядке документа.

**0.3111 · AIR 50/51.** Для активации через `ExtensionContext.loadExtension(id, null)` хост может заранее зарегистрировать [проверенный ANE](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) или [обработчики FRE](FVM_FRE_EXTENSION_DEFER.ru.md). До активации createExtensionContext возвращает null, а [fvm_fre_context_create](../include/flashvm/fre.h#L101) возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[English](FVM_FRE_EXTENSION_OPEN_ANE.md) · [FRE](FRE_ADAPTER.ru.md) · [ANE](FVM_ANE_READ_LIBRARY.ru.md) · [fre.h](../include/flashvm/fre.h) · [ane_library.c](../src/capi/ane_library.c)

~~~c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_open_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, FVM_FREExtension **out);
~~~

Вызовите в потоке живого owner и слинкуйте приложение C89 с flashvm. Передайте архив ZIP32 длиной archive_size, регистрацию хоста и отдельный выход. Срезы имён содержат длину без завершающего нуля. Задайте struct_size по текущему заголовку. Все буферы доступны до возврата. Держите обработчики доступными до закрытия расширения. Хост проверяет происхождение, соответствие кода регистрации и ABI.

В applicationDeployment должны точно совпасть id, versionNumber, платформа, nativeLibrary и initializer. Для финализатора одновременно укажите имя и указатель либо оставьте оба пустыми. Проверяются непересекающиеся локальные записи дескриптора, library.swf и библиотеки одной платформы. Применяются ограничения ZIP, AVM2 и заголовков ELF или PE из читателя ANE. Передайте в image и image_size независимый эталон нативной библиотеки хоста размером до 64 МиБ. Сверяются все байты. Функция не ищет символы, не загружает файлы и не исполняет SWF. Даже полное совпадение образа само по себе не подтверждает доверие.

При [FVM_OK](../include/flashvm/flashvm.h#L44) выход содержит расширение хоста. Создайте [контекст](FVM_FRE_CONTEXT_CREATE.ru.md), освободите его через [dispose](FVM_FRE_CONTEXT_DISPOSE.ru.md), затем [закройте расширение](FVM_FRE_EXTENSION_CLOSE.ru.md). При отказе выход прежний. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверные аргументы регистрации, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) может означать отличия версии, имени или содержимого, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) включает default и deviceDeployment. Ошибки ZIP, ограничений размера, памяти и [открытия FRE](FVM_FRE_EXTENSION_OPEN.ru.md) передаются вызывающему. При отказе проверки архива инициализатор не вызывается.

## Пример без финализатора

В [проверке](../tests/ane/fre_binding.inc) обработчик хоста возвращает 42. После удаления контекста закреплённая функция возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Для теста с реальным образом выполните flashvm_tests_ane_library_dso через CTest на поддерживаемой платформе.

~~~c
#include "flashvm/fre.h"

FVM_Result register_demo(FVM_Context *owner, const void *archive, size_t size,
    const void *reference, size_t length, FREInitializer init, FVM_FREExtension **out)
{
    FVM_FREBinding binding = {0};
    binding.struct_size = sizeof(binding);
    binding.id.data = "org.flashvm.library";
    binding.id.size = sizeof("org.flashvm.library")-1;
    binding.version.data = "1";
    binding.version.size = 1;
    binding.platform.data = "Linux-x86-64";
    binding.platform.size = sizeof("Linux-x86-64")-1;
    binding.library.data = "demo.so";
    binding.library.size = sizeof("demo.so")-1;
    binding.initializer.data = "init";
    binding.initializer.size = 4;
    binding.image = reference;
    binding.image_size = length;
    binding.open = init;
    return fvm_fre_extension_open_ane(owner,archive,size,&binding,out);
}
~~~

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `FVM_FREBinding` | struct | [include/flashvm/fre.h:71](../include/flashvm/fre.h#L71) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
