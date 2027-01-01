# fvm_fre_extension_close

**0.3111 · AIR 50/51.** Для активации через `ExtensionContext.loadExtension(id, null)` хост может заранее зарегистрировать [проверенный ANE](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) или [обработчики FRE](FVM_FRE_EXTENSION_DEFER.ru.md). До активации createExtensionContext возвращает null, а [fvm_fre_context_create](../include/flashvm/fre.h#L101) возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

Для [фабрики AIR](FVM_FRE_EXTENSION_PUBLISH.ru.md) копируется ID длиной от 1 до 1024 байт. Хост задаёт положительный лимит живых экземпляров AS3. При исчерпании лимита создание возвращает null без входа в инициализатор. [Тесты](../tests/fre_air.cpp) проверяют отказ, завершение и повторное использование места.

[English](FVM_FRE_EXTENSION_CLOSE.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Заголовок](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_context.cpp)

Завершите [расширение](FVM_FRE_EXTENSION_OPEN.ru.md) после явного
[освобождения](FVM_FRE_CONTEXT_DISPOSE.ru.md) всех созданных хостом контекстов. Адаптер
вызывает необязательный финализатор расширения с исходным extensionData.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_close(FVM_FREExtension *extension);
```

Линковка с `flashvm`. Это интерфейс хоста для доверенных обработчиков на уровне
исходников. Вызов синхронный в потоке владельца, без переключения потока,
флагов и отмены.

Передайте ненулевой дескриптор `extension`, которым владеет хост.
Сохраняйте нативный код и extensionData до завершения операции. При успехе
дескриптор уничтожается даже при отсутствии финализатора. Сроком жизни
любой отдельно загруженной нативной библиотеки управляет хост.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает нулевой дескриптор, занятость или наличие
хотя бы одного контекста хоста. При отказе действующий дескриптор сохраняется.
Дождитесь возврата обработчиков, освободите все контексты и повторите
операцию в потоке владельца. При [FVM_OK](../include/flashvm/flashvm.h#L44) расширение закрыто. При [FVM_ERROR](../include/flashvm/flashvm.h#L45)
из-за исключения финализатора **дескриптор также уничтожен**.
Не используйте этот указатель повторно и не вызывайте финализатор дважды.

Уничтожение VM отсоединяет владельца без запуска нативных финализаторов.
Даже после уничтожения VM требуется явно освободить каждый контекст хоста и затем
закрыть расширение. Отсоединённый дескриптор не позволяет создавать новые
контексты.

## Пример

Передайте адрес дескриптора расширения из примера счётчика. Вызовите эту
функцию и при ошибке создания контекста после успешного открытия. Если
экземпляр создан, сначала завершите его через dispose_counter. При отказе
от закрытия указатель сохраняется для следующей попытки.

```c
FVM_Result close_counter(FVM_FREExtension **extension)
{
    FVM_Result status = fvm_fre_extension_close(*extension);
    if (status == FVM_OK || status == FVM_ERROR)
    {
        *extension = NULL;
    }
    return status;
}
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
