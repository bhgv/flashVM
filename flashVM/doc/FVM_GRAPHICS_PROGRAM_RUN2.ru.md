# fvm_graphics_program_run2

[English](FVM_GRAPHICS_PROGRAM_RUN2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#varyings-02804) · [Implementation / Реализация](../src/capi/graphics_program_execute.c)

## Синтаксис

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run2(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs2 *inputs,
    FVM_GraphicsShaderOutputs2 *out);
```

Вычисляет одну вершину либо фрагмент уже загруженной программы. В отличие от
прежних записей вход содержит 250 строк констант, восемь строк атрибутов и десять
varying. Обе версии формата выполняются общим проверенным планом; AGAL1 сохраняет
свои пределы каждой стадии.

- `device`: живое устройство потока владельца.
- `handle`: живая загруженная программа этого устройства.
- `stage`: [FVM_GRAPHICS_SHADER_VERTEX](../include/flashvm/graphics_program.h#L27) либо [FVM_GRAPHICS_SHADER_FRAGMENT](../include/flashvm/graphics_program.h#L28).
- `inputs`: заимствованная [FVM_GraphicsShaderInputs2](../include/flashvm/graphics_program2.h#L21); точный struct_size, строки float4 в порядке регистров. Во фрагменте доступно лишь 28/64 строки констант согласно версии. Конечны только фактически прочитанные компоненты.
- `out`: записываемая [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L32) с точным struct_size. Вершина выдаёт clip-позицию и десять varying, фрагмент — цвет и флаг discard. Незадействованные компоненты нулевые.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует полный выход. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — null, неверный размер, старый токен, неверная стадия или неконечное чтение/ошибка арифметики. [FVM_ERROR](../include/flashvm/flashvm.h#L45) — недоступное либо неготовое состояние; ошибки семплеров и провайдера передаются. При любом отказе выход целиком неизменен. Эффективное состояние семплеров используется только для привязанной программы, иначе статическое декодированное. Явная выборка использует LOD ноль плюс bias, не соседей растра.

Доступно с 0.2804, заголовок C89, библиотека FlashVM. Синхронно в потоке владельца; устройство/токен не передаются, записи не удерживаются. Callback не может повторно входить в устройство. Допуск Standard и GPU остаётся отдельным.

## Пример

```c
/* Prepare explicit input storage. / Подготовить явные входы. */
FVM_GraphicsShaderInputs2 input;
FVM_GraphicsShaderOutputs2 out;
memset(&input, 0, sizeof(input));
input.struct_size = sizeof(input);
out.struct_size = sizeof(out);
if (fvm_graphics_program_run2(device, program, FVM_GRAPHICS_SHADER_VERTEX, &input, &out) != FVM_OK)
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
| `fvm_graphics_program_run2` | function | [include/flashvm/graphics_program2.h:47](../include/flashvm/graphics_program2.h#L47) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GRAPHICS_SHADER_VERTEX` | enum constant | [include/flashvm/graphics_program.h:27](../include/flashvm/graphics_program.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:21](../include/flashvm/graphics_program2.h#L21) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:32](../include/flashvm/graphics_program2.h#L32) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
