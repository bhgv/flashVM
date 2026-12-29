# fvm_graphics_program_glsl

[English](FVM_GRAPHICS_PROGRAM_GLSL.md) · [Концепция](GRAPHICS_PROGRAM.ru.md) · [Пример](../examples/embedding/graphics_program/README.ru.md)

Выдаёт GLSL из уже принятой неизменной пары программ. Один промежуточный
план используется для CPU-вычислений и понижения в исходный текст.

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_glsl(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    FVM_GraphicsShaderDialect dialect, char *text, size_t capacity,
    size_t *required);
```

- `device`, `handle`: живая программа этого устройства.
- `stage`: [FVM_GRAPHICS_SHADER_VERTEX](../include/flashvm/graphics_program.h#L27) или [FVM_GRAPHICS_SHADER_FRAGMENT](../include/flashvm/graphics_program.h#L28).
- `dialect`: [FVM_GRAPHICS_GLSL_120](../include/flashvm/graphics_program.h#L229) или [FVM_GRAPHICS_ESSL_100](../include/flashvm/graphics_program.h#L230), не
  утверждение о поддержке выбранного профиля провайдером.
- `text`: буфер вызывающего либо null для запроса размера.
- `capacity`: доступные байты, ноль при text=null.
- `required`: ненулевой доступный для записи размер в байтах с конечным
  NUL. Не должен пересекаться с памятью text.

[FVM_OK](../include/flashvm/flashvm.h#L44) выдаёт точный размер при запросе либо полный текст с NUL.
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — малый ненулевой буфер: required заполнен, text
неизменен. [FVM_ERROR](../include/flashvm/flashvm.h#L45) для пустой программы. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при
неверном токене, стадии, диалекте, required или null text и ненулевом
capacity. Другие ошибки сохраняют оба выхода.

Без выделения, компилятора, драйвера, GPU, выборки и растеризации.
Синхронно, только поток владельца. Текст принадлежит вызывающему и
не изменится после замены программы. Нативный C API v0.2690.

Начиная с v0.2725 косвенный вершинный vc использует массив uniform
`fvm_vc[128]` для всех вершинных констант этого плана. Имена чисто прямых
планов без изменений. См. [адресацию и ограничения GPU](GRAPHICS_PROGRAM.ru.md).

## Пример

```c
size_t bytes;
char *shader;
if (fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_FRAGMENT,
        FVM_GRAPHICS_ESSL_100, NULL, 0, &bytes) == FVM_OK)
{
    shader = (char *)malloc(bytes);
    if (shader)
    {
        if (fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_FRAGMENT,
                FVM_GRAPHICS_ESSL_100, shader, bytes, &bytes) == FVM_OK)
        {
            puts(shader);
        }
        free(shader);
    }
}
```

Между запросом и выдачей нельзя менять программу или нужно повторить запрос
размера после отказа из-за малого буфера. В полном
[примере](../examples/embedding/graphics_program/README.ru.md) сначала
создаётся программа. См. [архитектуру провайдеров](GRAPHICS_BACKEND_CHOICES.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_ESSL_100` | enum constant | [include/flashvm/graphics_program.h:230](../include/flashvm/graphics_program.h#L230) |
| `FVM_GRAPHICS_GLSL_120` | enum constant | [include/flashvm/graphics_program.h:229](../include/flashvm/graphics_program.h#L229) |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:243](../include/flashvm/graphics_program.h#L243) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GRAPHICS_SHADER_VERTEX` | enum constant | [include/flashvm/graphics_program.h:27](../include/flashvm/graphics_program.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderDialect` | enum | [include/flashvm/graphics_program.h:227](../include/flashvm/graphics_program.h#L227) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
