# fvm_stage3d_configure

[English](FVM_STAGE3D_CONFIGURE.md) · [Счётчик и режим](FVM_STAGE3D_GET_CONFIG.ru.md) · [Архитектура](AVM2_STAGE3D.ru.md) · [Композиция](FVM_STAGE3D_COMPOSITE.ru.md)

Выбрать число программных плоскостей Stage3D и режим их наложения для всего контекста VM. Это расширение C ABI FlashVM для встраиваемого приложения, а не метод Adobe ActionScript.

## Синтаксис

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_configure(FVM_Context *context, unsigned int count, int alpha);
```

Библиотека: flashvm.

## Параметры, порядок и время жизни

- context: заимствованный живой контекст VM. Только поток владельца вне выполнения скрипта, импорта, продвижения SWF, callback GC и разрушения. Параллельное использование запрещено.
- count: от 0 до [`FVM_STAGE3D_MAX_PLANES`](../include/flashvm/stage3d.h#L55) (4) включительно. Начальная политика встраивания — [`FVM_STAGE3D_DEFAULT_PLANES`](../include/flashvm/stage3d.h#L56) (1). Ноль означает пустой фиксированный вектор stage3Ds, без компоновки. Настольный плеер явно выбирает четыре до загрузки SWF.
- alpha: 0 — непрозрачный viewport (по умолчанию), 1 — смешивание source-over для автономного хоста. Выбор изменяет только компоновку в кадр хоста, не альфу front/readback, цвет цели или шейдеры.

Меньший индекс рисуется раньше большего. Уменьшение count немедленно отменяет запросы, освобождает нативные устройства и делает старые удалённые обёртки непригодными. Оставшиеся индексы сохраняют идентичность. Увеличение лишь допускает новые индексы — объекты создаются лениво при чтении stage3Ds, устройства при обработке запросов. Старые векторы являются снимками; удалённые ссылки не оживают. Повторный вызов с текущей конфигурацией — no-op. При изменении запрашивается новая отрисовка, без исполнения AS3. Политика остаётся после успешной смены фильма, а все прежние плоскости удаляются. Указатель context не удерживается.

## Результаты

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): политика принята, включая no-op.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): нулевой/недопустимый контекст, неверный count/alpha или недопустимая фаза. Политика и устройства остаются прежними.
- Иные ошибки запроса отрисовки передаются до изменения конфигурации.

## Пример C90

После создания контекста, перед загрузкой своего SWF, разрешить два слоя с альфой:

```c
/* EN: Owner context already created. RU: Контекст уже создан владельцем. */
FVM_Result status = fvm_stage3d_configure(context, 2U, 1);
if (status != FVM_OK)
{
    /* EN: Handle error before loading. RU: Обработать ошибку до загрузки. */
    return status;
}
```

[Тестовый сценарий и сборка](../examples/actionscript/swf13_stage3d_draw/README.ru.md) выполняют этот вызов в живом SWF с обоими движками. Бюджет 32 МиБ на каждое CPU-устройство не равен общему RSS; при четырёх устройствах до 128 МиБ логических ресурсов плюс временные снимки, VM и прочие расходы. GPU и точный исторический порядок индексов не приняты. [Реализация](../src/capi/stage3d_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure` | function | [include/flashvm/stage3d.h:71](../include/flashvm/stage3d.h#L71) |
| `FVM_STAGE3D_DEFAULT_PLANES` | macro / define | [include/flashvm/stage3d.h:56](../include/flashvm/stage3d.h#L56) |
| `FVM_STAGE3D_MAX_PLANES` | macro / define | [include/flashvm/stage3d.h:55](../include/flashvm/stage3d.h#L55) |
<!-- source-links:end -->
