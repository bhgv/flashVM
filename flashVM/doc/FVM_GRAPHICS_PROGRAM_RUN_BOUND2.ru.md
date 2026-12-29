# fvm_graphics_program_run_bound2

[English](FVM_GRAPHICS_PROGRAM_RUN_BOUND2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#varyings-02804) · [Implementation / Реализация](../src/capi/graphics_program_execute.c)

## Синтаксис

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run_bound2(FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs2 *inputs, FVM_GraphicsShaderOutputs2 *out);
```

Выполняет один вызов выбранной программы с полными записями varying.
Банк констант устройства выбранной стадии заменяет `inputs.constants`.
Доступные регистры определяет фактически допущенная версия.

- `device`: живое устройство потока владельца с привязанной загруженной программой.
- `stage`: перечисление вершины/фрагмента из graphics_program.h.
- `inputs`: заимствованная [FVM_GraphicsShaderInputs2](../include/flashvm/graphics_program2.h#L21) точного размера; атрибуты для вершины, varying для фрагмента. Константы вызывающего игнорируются.
- `out`: [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L32) точного размера, запись только при успехе.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует полный результат; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — нет выбранной программы, [FVM_ERROR](../include/flashvm/flashvm.h#L45) — потеря или неготовность устройства/программы. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — null, неверный размер, стадия либо вход шейдера. Остальные статусы семплера/провайдера передаются. Используется эффективное состояние семплера. Без растра и отправки GPU. Привязка и константы не меняются.

Доступно с 0.2804, заголовок C89, библиотека FlashVM. Синхронно в потоке владельца; устройство/токен не передаются, записи не удерживаются. Callback не может повторно входить в устройство. Допуск Standard и GPU остаётся отдельным.

## Пример

```c
/* Prepare explicit input storage. / Подготовить явные входы. */
FVM_GraphicsShaderInputs2 input;
FVM_GraphicsShaderOutputs2 out;
memset(&input, 0, sizeof(input));
input.struct_size = sizeof(input);
out.struct_size = sizeof(out);
if (fvm_graphics_program_run_bound2(device, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) != FVM_OK)
{
    /* Handle invocation error. / Обработать ошибку вызова. */
}
```

[Исполняемые тесты](../tests/graphics_program_agal2_varyings.c) создают, загружают, привязывают программу и проверяют полные записи.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_run_bound2` | function | [include/flashvm/graphics_program2.h:92](../include/flashvm/graphics_program2.h#L92) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:21](../include/flashvm/graphics_program2.h#L21) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:32](../include/flashvm/graphics_program2.h#L32) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
