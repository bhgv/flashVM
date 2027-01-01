# fvm_fre_extension_defer_ane

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo и ExtensionInfo.load](AIR_EXTENSION_INFO.ru.md) позволяют проверить регистрацию, прочитать метаданные и запустить расширение. Для переводов выбирается первая непустая запись XML в порядке документа.

[English](FVM_FRE_EXTENSION_DEFER_ANE.md) · [FRE](FRE_ADAPTER.ru.md) · [fvm_fre_extension_defer](FVM_FRE_EXTENSION_DEFER.ru.md) · [fre.h](../include/flashvm/fre.h) · [C](../src/capi/ane_library.c)

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_defer_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, size_t guest_limit,
    FVM_FREExtension **out);
~~~

Хост передаёт archive_size байтов ZIP32, независимый эталон образа и обработчики в binding. При регистрации действуют [те же проверки](FVM_FRE_EXTENSION_OPEN_ANE.ru.md) дескриптора, версии, платформы, library.swf и совпадения всех байтов нативной библиотеки. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает несовпадение, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) включает неподдерживаемый тип развёртывания. Ошибки разбора передаются хосту. Идентификатор берётся из binding->id. Архив и буферы нужны до возврата из функции. Хост отвечает за происхождение и ABI библиотеки. Проверка не выполняет код из архива. См. [проверку с библиотекой](../tests/ane/fre_binding.inc).

Вызовите в свободном потоке владельца вне GC и обратных вызовов. Правила [публикации](FVM_FRE_EXTENSION_PUBLISH.ru.md) определяют уникальное имя в пределах VM и положительный лимит одновременных экземпляров AS3 guest_limit. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) включает нулевой лимит, неверный или занятый ID. При нехватке памяти возможен [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Только [FVM_OK](../include/flashvm/flashvm.h#L44) записывает в out дескриптор хоста. Не вызывайте publish повторно. Храните код обработчиков до [закрытия](FVM_FRE_EXTENSION_CLOSE.ru.md).

До активации createExtensionContext возвращает null, [fvm_fre_context_create](../include/flashvm/fre.h#L101) возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). В AIR 50 и 51 первый вызов loadExtension запускает инициализатор. Повторный вызов для действующей регистрации возвращает true. Для неизвестного ID или отсутствующей фабрики результат false. Неверный ID и каталог, отличный от null, дают ArgumentError. Загрузки по пути нет. При неполной таблице выполняется однократная очистка. При исключении C++ первая попытка возвращает [FVM_ERROR](../include/flashvm/flashvm.h#L45) хосту. Повторного запуска после отказа нет. Закройте дескриптор и зарегистрируйте заново. При отмене до первой попытки оба обработчика пропускаются. [Тест](../tests/fre_air_delayed.inc) охватывает также отсутствие метода в SWF 44.

~~~as3
import flash.external.ExtensionContext;
if (ExtensionContext.loadExtension("org.demo", null)) {
    var ctx:ExtensionContext = ExtensionContext.createExtensionContext("org.demo", null);
    if (ctx != null) {
        ctx.dispose();
    }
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
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_defer` | function | [include/flashvm/fre.h:227](../include/flashvm/fre.h#L227) |
| `fvm_fre_extension_defer_ane` | function | [include/flashvm/fre.h:235](../include/flashvm/fre.h#L235) |
| `FVM_FREBinding` | struct | [include/flashvm/fre.h:71](../include/flashvm/fre.h#L71) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
