# fvm_stage3d_set_renderer

[English](FVM_STAGE3D_SET_RENDERER.md) · [Автовыбор](STAGE3D_GLES.ru.md) · [Указатель API](API_INDEX.ru.md)

Режим по умолчанию действует и при следующем [внеэкранном выводе сетки](FVM_STAGE3D_MESH_RENDERER_INFO.ru.md).

Задаёт политику хоста для будущих запросов AUTO и согласования профилей. Позволяет сравнить ролик с эталонной растеризацией или проверить путь GLES на машине с программным драйвером.

```c
#include <flashvm/stage3d_renderer.h>
FVM_Result fvm_stage3d_set_renderer(FVM_Context *context, int policy);
```

Подключите библиотеку flashvm. Передайте заимствованный живой context в потоке владельца вне исполнения сценария, загрузки, GC и удаления. Функция меняет только число. Вызовов драйвера и обработчиков нет.

| policy | Что произойдёт при следующем AUTO |
| --- | --- |
| [FVM_STAGE3D_AUTO](../include/flashvm/stage3d_renderer.h#L14) (0, по умолчанию) | Проверка EGL вне окна, выбор проверенного аппаратного драйвера или CPU. |
| [FVM_STAGE3D_CPU](../include/flashvm/stage3d_renderer.h#L15) (1) | Немедленный выбор CPU без поиска драйвера. |
| [FVM_STAGE3D_ALLOW_SOFTWARE_GL](../include/flashvm/stage3d_renderer.h#L16) (2) | Допускается также работающий программный GLES. Без рабочего драйвера выбирается CPU. |
| [`FVM_STAGE3D_GLES3`](../include/flashvm/stage3d_renderer.h#L17) (3) | Явный аппаратный GLES; при недоступности запрос отклоняется. |

SOFTWARE в AS3 выбирает CPU. Согласование профилей всё равно требует GPU. Extended и обычные запросы Standard выбирают CPU. При включённом бюджете Standard режим ALLOW_SOFTWARE_GL допускает подходящие вызовы GLES для диагностики, но не аппаратное согласование. Смена политики сохраняет уже поставленные запросы, не переключает текущее устройство немедленно и не вызывает событие. Для действующего слоя используйте [немедленное переключение](STAGE3D_RUNTIME_RENDERERS.ru.md). Пересоздание после потери сохраняет прежний выбор.

[FVM_OK](../include/flashvm/flashvm.h#L44) подтверждает установку. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает пустой контекст, недопустимую фазу или неизвестный режим. При отказе прежняя политика сохраняется. После события проверьте [снимок рендерера](FVM_STAGE3D_RENDERER_INFO.ru.md).

```c
FVM_Result use_reference(FVM_Context *vm)
{
    return fvm_stage3d_set_renderer(vm, FVM_STAGE3D_CPU);
}
```

[Объявление](../include/flashvm/stage3d_renderer.h) · [Реализация](../src/capi/stage3d_c.cpp) · [Очередь и потеря](../src/avm2/stage3d_requests.cpp) · [Тест моделей](../tests/avm2_stage3d_models.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_STAGE3D_ALLOW_SOFTWARE_GL` | macro / define | [include/flashvm/stage3d_renderer.h:16](../include/flashvm/stage3d_renderer.h#L16) |
| `FVM_STAGE3D_AUTO` | macro / define | [include/flashvm/stage3d_renderer.h:14](../include/flashvm/stage3d_renderer.h#L14) |
| `FVM_STAGE3D_CPU` | macro / define | [include/flashvm/stage3d_renderer.h:15](../include/flashvm/stage3d_renderer.h#L15) |
| `FVM_STAGE3D_GLES3` | macro / define | [include/flashvm/stage3d_renderer.h:17](../include/flashvm/stage3d_renderer.h#L17) |
| `fvm_stage3d_set_renderer` | function | [include/flashvm/stage3d_renderer.h:40](../include/flashvm/stage3d_renderer.h#L40) |
<!-- source-links:end -->
