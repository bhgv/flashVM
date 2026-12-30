# fvm_native_lease_create

[English](FVM_NATIVE_LEASE_CREATE.md) · [Передача функций локальных модулей и DisVM без глобальных имён](AIR_RUNTIME.ru.md#native-private)

```c
#include "flashvm/native_lease.h"
#include "flashvm/function.h"

FVM_Result fvm_native_lease_create(FVM_Context *context, FVM_NativeFunction callback,
    void *userdata, FVM_Object *capture, FVM_Object **function, FVM_NativeLease *out);
```

Подключите flashvm. Вызывайте только в потоке владельца вне сборки мусора и уничтожения контекста. Флагов и значений по умолчанию нет.

Создаёт Function для доверенного обработчика хоста без публикации имени.
Передайте контекст владельца, ненулевой callback, заимствованные userdata (допустим
NULL) и необязательный объект capture из этого контекста. Обработчик получает
обычного получателя, массив аргументов и место для результата. Сохраняйте код
и userdata до успешного отзыва или уничтожения владельца. До этого момента
сборщик удерживает capture, даже если сама функция уже недостижима. Саму функцию
закрепите до сборки мусора. В отдельные доступные для записи ячейки function и out
поступят объект и ненулевой локальный номер. Каждая регистрация независима.

[FVM_OK](../include/flashvm/flashvm.h#L44) заполняет обе ячейки. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает недоступного владельца,
чужой capture, отсутствие callback или выхода. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает нехватку
памяти или номеров. Ошибка сохраняет оба выхода. Во время вызова отзыв запрещён.
После успешного [fvm_native_lease_revoke](../include/flashvm/native_lease.h#L48) сохранённые копии возвращают [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).
Вход для хоста сохраняет раскладку согласуемых таблиц v1–v3.

## Пример

Имея callback без аргументов, ctx, state и [FVM_Value](../include/flashvm/value.h#L26) value, вызовите функцию один раз и отзовите номер даже при ошибке вызова. Если отзыв не удался, сохраните state.

```c
FVM_Object *fn;
FVM_NativeLease id;
FVM_Result status = fvm_native_lease_create(ctx, callback, state, NULL, &fn, &id);
if (status == FVM_OK)
{
    status = fvm_function_invoke(ctx, fn, NULL, 0, NULL, &value);
    if (fvm_native_lease_revoke(ctx, id) != FVM_OK)
    {
        return FVM_ERROR;
    }
}
return status;
```

[Реализация](../src/capi/native_lease.cpp) · [Запускаемый тест](../tests/native_lease.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:48](../include/flashvm/native_lease.h#L48) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:234](../src/core/runtime.hpp#L234) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
