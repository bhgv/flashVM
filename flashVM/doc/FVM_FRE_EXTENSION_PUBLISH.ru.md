# fvm_fre_extension_publish

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo и ExtensionInfo.load](AIR_EXTENSION_INFO.ru.md) позволяют проверить регистрацию, прочитать метаданные и запустить расширение. Для переводов выбирается первая непустая запись XML в порядке документа.

**0.3112 · ExtensionContext.call.** Для экземпляра из AS3 неизвестная функция или неправильное имя, включая встроенный ноль, дают ArgumentError. После dispose и при недействительном токене результата возникает Error. У этих исключений errorID равен 0. Закрытая метка принадлежит функции, поэтому правило сохраняется после сборки мусора и при вызове сохранённой ссылки с другим получателем. Указатель на уничтоженный контекст не нужен. [Адаптер AVM2](../src/avm2/native_lease_call.cpp) сохраняет ошибки памяти, неподдерживаемых данных и лимитов выполнения. Для объектов, созданных хостом, и прямых вызовов через [fvm_function_invoke](../include/flashvm/function.h#L79) действуют коды C API. [Тест](../tests/fre_air.cpp) проверяет SWF 44, 50 и 51 в обоих режимах.

**0.3111 · AIR 50/51.** Для активации через `ExtensionContext.loadExtension(id, null)` хост может заранее зарегистрировать [проверенный ANE](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) или [обработчики FRE](FVM_FRE_EXTENSION_DEFER.ru.md). До активации createExtensionContext возвращает null, а [fvm_fre_context_create](../include/flashvm/fre.h#L101) возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

**0.3107 · StatusEvent.** Каждый успешный вызов [fvm_advance](FVM_ADVANCE.ru.md) для активного корня AIR вне паузы, даже с нулевым временем, после обычной работы плеера доставляет не более одного уведомления в созданный из AS3 ExtensionContext. [Диспетчер](../src/capi/fre_dispatch.cpp) чередует расширения и экземпляры до входа в слушатель. У каждого экземпляра своя очередь FIFO. Во время вызова слушателя блокировка реестра снята. Слушатель вправе вызвать dispose, который удалит оставшиеся сообщения своего контекста. При исключении ошибка передаётся вызывающему, событие уже извлечено. Контексты, явно созданные хостом, по-прежнему используют [ручную доставку](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md). Прямой шаг MovieClip не опрашивает очередь. [Тест](../tests/fre_air.cpp) проверяет паузу, повторный вход, исключения, самоотзыв и три одновременные очереди.

[English](FVM_FRE_EXTENSION_PUBLISH.md) · [FRE](FRE_ADAPTER.ru.md) · [Заголовок](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_factory.inc)

Фильм AIR может выбрать тип контекста после явной публикации доверенной фабрики хостом. Сначала [откройте расширение](FVM_FRE_EXTENSION_OPEN.ru.md) или [проверьте пару библиотек ANE](FVM_FRE_EXTENSION_OPEN_ANE.ru.md). Используйте согласованное имя, для ANE укажите ID из дескриптора. К регистрации имеют доступ все фильмы AIR в этой VM, включая загруженные домены AIR. Недоверенный фильм размещайте в отдельной VM.

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_publish(FVM_FREExtension *extension,
    const char *identity, size_t guest_limit);
~~~

Линковка с flashvm. Вызывайте синхронно в свободном потоке владельца вне GC и обработчиков. Расширение остаётся у хоста. Функция копирует строку identity с завершающим нулём и различает регистр. Используйте непустые части из латинских букв ASCII, цифр, дефиса и знака подчёркивания. Точка разделяет части. Длина всего ID до [FVM_FRE_NAME_LIMIT](../include/flashvm/fre.h#L15) байт без нуля. Положительное число guest_limit задаёт максимум одновременных экземпляров AS3 этого расширения. У контекстов, созданных хостом вручную, отдельный учёт. Операция не запускает код из архива, не читает файлы и не регистрирует глобальные символы.

[FVM_OK](../include/flashvm/flashvm.h#L44) означает однократную публикацию. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) возвращается при отсутствии или отсоединении дескриптора, занятости, ошибке в имени, совпадении имён, повторной публикации и нулевом лимите. При отказе реестр сохраняется. [Закрытие](FVM_FRE_EXTENSION_CLOSE.ru.md) удаляет регистрацию и завершает оставшиеся экземпляры AS3, включая случай после уничтожения VM. Сначала освободите созданные хостом контексты. Сборщик мусора не вызывает нативные финализаторы.

## Вызов из ActionScript

Если хост вызвал `fvm_fre_extension_publish(extension, "org.demo", 1)` с [тестовыми обработчиками](../tests/fre_air.cpp), нативный обработчик read в этом фрагменте вернёт 42.

~~~as3
import flash.external.ExtensionContext;
var ctx:ExtensionContext = ExtensionContext.createExtensionContext("org.demo", "demo");
if (ctx != null) {
    ctx.actionScriptData = 42;
    trace(ctx.call("read"));
    ctx.dispose();
}
~~~

Фабрика принимает тип в UTF-8 без внутренних нулей длиной до [FVM_FRE_NAME_LIMIT](../include/flashvm/fre.h#L15) байт. Пустая строка и null различаются. При отсутствии ID, исчерпании лимита и отказе инициализатора результат равен null. Неверный ID или тип вызывает ArgumentError. Ошибка выделения памяти передаётся вызывающему. Повторный dispose безвреден. Завершение отбрасывает ожидающие события и отзывает сохранённые функции. Для освобождения места явно вызывайте dispose. До этого или до закрытия расширения хостом экземпляры закреплены. [API AIR](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionContext.html) реализован частично. Динамическая загрузка пакетов, доступ к каталогу и полное соответствие ошибок SDK открыты. CTest flashvm_tests_fre_air проверяет SWF 44, 50 и 51 в интерпретаторе и JIT, в том числе извлечение метода dispose и завершение после отсоединения.

Зарегистрируйте обработчик до возврата в плеер. В этом фрагменте слушатель закрывает контекст после первого успешного результата. Отправители должны прекратить использование отозванного токена.

~~~as3
ctx.addEventListener("status", function(event:Object):void {
    trace(event.code, event.level);
    if (event.code == "job.done") {
        ctx.dispose();
    }
});
~~~

Пример с функцией read из теста. Второй обработчик перехватывает ошибку сохранённой ссылки после dispose.

~~~as3
var saved:Function = ctx.call;
try {
    ctx.call("missing");
} catch (badName:ArgumentError) {
    trace(badName.message);
}
ctx.dispose();
try {
    saved("read");
} catch (closed:Error) {
    trace(closed.message);
}
~~~

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_publish` | function | [include/flashvm/fre.h:161](../include/flashvm/fre.h#L161) |
| `FVM_FRE_NAME_LIMIT` | macro / define | [include/flashvm/fre.h:15](../include/flashvm/fre.h#L15) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
