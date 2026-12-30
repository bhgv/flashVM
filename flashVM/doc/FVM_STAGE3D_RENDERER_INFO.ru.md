# fvm_stage3d_renderer_info

[English](FVM_STAGE3D_RENDERER_INFO.md) · [Проверка драйвера](STAGE3D_GLES.ru.md) · [Выбор политики](FVM_STAGE3D_SET_RENDERER.ru.md)

Возвращает снимок действующего рендерера, причину выбора и счётчики поколения. Сравните два снимка одного слоя в рамках поколения, чтобы узнать, кто растеризовал пакет.

```c
#include <flashvm/stage3d_renderer.h>
FVM_Result fvm_stage3d_renderer_info(FVM_Context *context, unsigned int index,
    FVM_Stage3DRendererInfo *out);
```

Подключите библиотеку flashvm. Вызывайте из потока владельца вне сценария, загрузки, GC и удаления. Функция не синхронизируется с GPU, не выделяет память и не вызывает гостевой код.

- context — заимствованный живой контекст ВМ.
- index — номер слоя от нуля до [настроенного числа слоёв](FVM_STAGE3D_CONFIGURE.ru.md) без верхней границы.
- out — доступная для записи структура вызывающей стороны. Задайте struct_size равным sizeof(*out). При успехе все поля копируются. Сохранённых заимствованных указателей нет.

[FVM_OK](../include/flashvm/flashvm.h#L44) возвращает снимок. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает, что у слоя нет текущего Context3D. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) указывает на неверные указатели, размер, номер или фазу исполнения. При ошибке выходная структура сохраняется полностью.

## Как читать результат

policy содержит фактический запрос. gles сообщает о подключённом контексте GLES. hardware равен 1 только у прошедшего проверку драйвера, определённого как аппаратный. renderer хранит имя найденного GL, включая отклонённый программный драйвер. Если имя получить не удалось, строка пуста. status сообщает причину выбора или перехода на CPU. Каждая строка вмещает до 159 байт и завершающий ноль.

gles_draws и cpu_draws считают завершённые пакеты растеризации до последующего сведения проб, загрузки результата и показа. Счётчики останавливаются на ULONG_MAX. Очистка кадра их не меняет. При смене режима на том же устройстве накопленные значения сохраняются. Новое поколение начинает с нуля. Показ отслеживайте отдельно через [снимок устройства](FVM_STAGE3D_INFO.ru.md).

```c
#include <stdio.h>
FVM_Result log_plane(FVM_Context *vm)
{
    FVM_Stage3DRendererInfo info;
    FVM_Result rc;
    info.struct_size = sizeof(info);
    rc = fvm_stage3d_renderer_info(vm, 0, &info);
    if (rc == FVM_OK)
    {
        printf("driver=%s hardware=%d GLES=%lu CPU=%lu %s\n",
            info.renderer, info.hardware, info.gles_draws, info.cpu_draws, info.status);
    }
    return rc;
}
```

[Объявление](../include/flashvm/stage3d_renderer.h) · [Реализация](../src/capi/stage3d_c.cpp) · [Счётчики](../src/capi/graphics_draw.c) · [Пример](../../ide/tutorials/flash-3d-api-host.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `FVM_Stage3DRendererInfo` | struct | [include/flashvm/stage3d_renderer.h:23](../include/flashvm/stage3d_renderer.h#L23) |
<!-- source-links:end -->
