# fvm_fre_context_object

**0.3112 · ExtensionContext.call.** Для экземпляра из AS3 неизвестная функция или неправильное имя, включая встроенный ноль, дают ArgumentError. После dispose и при недействительном токене результата возникает Error. У этих исключений errorID равен 0. Закрытая метка принадлежит функции, поэтому правило сохраняется после сборки мусора и при вызове сохранённой ссылки с другим получателем. Указатель на уничтоженный контекст не нужен. [Адаптер AVM2](../src/avm2/native_lease_call.cpp) сохраняет ошибки памяти, неподдерживаемых данных и лимитов выполнения. Для объектов, созданных хостом, и прямых вызовов через [fvm_function_invoke](../include/flashvm/function.h#L79) действуют коды C API. [Тест](../tests/fre_air.cpp) проверяет SWF 44, 50 и 51 в обоих режимах.

**0.3107 · StatusEvent.** Каждый успешный вызов [fvm_advance](FVM_ADVANCE.ru.md) для активного корня AIR вне паузы, даже с нулевым временем, после обычной работы плеера доставляет не более одного уведомления в созданный из AS3 ExtensionContext. [Диспетчер](../src/capi/fre_dispatch.cpp) чередует расширения и экземпляры до входа в слушатель. У каждого экземпляра своя очередь FIFO. Во время вызова слушателя блокировка реестра снята. Слушатель вправе вызвать dispose, который удалит оставшиеся сообщения своего контекста. При исключении ошибка передаётся вызывающему, событие уже извлечено. Контексты, явно созданные хостом, по-прежнему используют [ручную доставку](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md). Прямой шаг MovieClip не опрашивает очередь. [Тест](../tests/fre_air.cpp) проверяет паузу, повторный вход, исключения, самоотзыв и три одновременные очереди.

Для [фабрики AIR](FVM_FRE_EXTENSION_PUBLISH.ru.md) копируется ID длиной от 1 до 1024 байт. Хост задаёт положительный лимит живых экземпляров AS3. При исчерпании лимита создание возвращает null без входа в инициализатор. [Тесты](../tests/fre_air.cpp) проверяют отказ, завершение и повторное использование места.

**0.3104 · Общие данные.** На [объекте, выданном хостом](FVM_FRE_CONTEXT_OBJECT.ru.md), используйте `ctx.actionScriptData = value` или `ctx["actionScriptData"]`. [Чтение](FREGETCONTEXTACTIONSCRIPTDATA.ru.md) и [запись](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) в FRE обращаются к тому же значению. Начальное значение null. Данные хоста и других контекстов независимы. Допустимы null, Boolean, Number, корректные строки UTF-8 явной длины и поддерживаемые локальные объекты FRE. Объект закрепляется с сохранением идентичности. Строка копируется вместе с внутренними нулями. Новое значение проверяется до освобождения старого. При неподдерживаемом типе или нехватке бюджета FRE сохраняются прежние данные. После закрытия контекста сохранённые ссылки теряют доступ.

~~~as3
function share(ctx:*):void {
    ctx.actionScriptData = {phase:"ready"};
    ctx.call("start", 42);
    trace(ctx["actionScriptData"]);
}
~~~

Пример предполагает, что хост зарегистрировал start. Это [свойство AIR](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionContext.html) доступно на переданном хостом объекте FlashVM. Поиск и закрытие расширения остаются у хоста.

[English](FVM_FRE_CONTEXT_OBJECT.md) · [FRE](FRE_ADAPTER.ru.md) · [fre.h](../include/flashvm/fre.h) · [fre_proxy.inc](../src/capi/fre_proxy.inc)

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_context_object(FVM_FREContext *context, FVM_Object **out);
~~~

Передайте объект в AS3 как динамически типизированное значение. Вызов context.call("change", 2) и обращение context["call"]("change", 2) используют [одну Function](FVM_FRE_CONTEXT_DISPATCHER.ru.md). Свойство call хранит закрытую отзываемую функцию. Обычные EventDispatcher такого метода не получают. Слушатель status устанавливается через addEventListener. Для доставки одного сообщения вызовите [fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md) с этим же объектом. Получатель видит его в target и currentTarget. Для этого объекта хоста используется ручной опрос.

Слинкуйте хост C89 с flashvm. Передайте живой context и отдельный выход out в потоке владельца вне сборки мусора и чужих вызовов. [FVM_OK](../include/flashvm/flashvm.h#L44) возвращает один и тот же заимствованный объект на каждый запрос. Разные контексты имеют разные объекты. Сборщик удерживает объект до [удаления контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md). Сохранившийся у гостя вызов после отзыва даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Хост отвечает за создание и удаление. Отдавайте этот объект только гостю, которому разрешена вся таблица функций.

При ошибке out сохраняется. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверный указатель, занятый либо отсоединённый контекст. Нехватка памяти даёт [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Ошибки создания и закрепления регистрации передаются вызывающему. Покрытие включает [вызовы](../tests/fre_context.cpp) и [события](../tests/fre_status_avm2.cpp) для SWF 9 и AIR SWF 51 в интерпретаторе и JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:199](../include/flashvm/fre.h#L199) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:217](../include/flashvm/fre.h#L217) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:53](../src/capi/fre_context_private.hpp#L53) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
